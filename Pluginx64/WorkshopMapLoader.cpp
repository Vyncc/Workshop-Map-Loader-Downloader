#include "pch.h"
#include "WorkshopMapLoader.h"


BAKKESMOD_PLUGIN(Pluginx64, "Workshop Map Loader & Downloader", "1.16.1", 0)

std::shared_ptr<CVarManagerWrapper> _globalCvarManager;
std::shared_ptr<GameWrapper> _globalGameWrapper;

namespace
{
	std::string TrimConfigValue(const std::string& p_value)
	{
		const size_t firstCharacter = p_value.find_first_not_of(" \t\r\n");
		if(firstCharacter == std::string::npos)
			return "";

		const size_t lastCharacter = p_value.find_last_not_of(" \t\r\n");
		return p_value.substr(firstCharacter, lastCharacter - firstCharacter + 1);
	}

	std::string ToLowerConfigValue(std::string p_value)
	{
		std::transform(p_value.begin(), p_value.end(), p_value.begin(), [](unsigned char p_character)
			{
				return static_cast<char>(std::tolower(p_character));
			});
		return p_value;
	}

	bool ParseConfigBool(const std::string& p_value, bool p_defaultValue)
	{
		const std::string value = ToLowerConfigValue(TrimConfigValue(p_value));
		if(value == "1" || value == "true" || value == "yes" || value == "on")
			return true;
		if(value == "0" || value == "false" || value == "no" || value == "off")
			return false;

		return p_defaultValue;
	}

	int ParseConfigInt(const std::string& p_value, int p_defaultValue, int p_minimum, int p_maximum)
	{
		try
		{
			size_t parsedCharacterCount = 0;
			const int value = std::stoi(TrimConfigValue(p_value), &parsedCharacterCount);
			if(parsedCharacterCount == TrimConfigValue(p_value).size() && value >= p_minimum && value <= p_maximum)
				return value;
		}
		catch(const std::exception&)
		{
		}

		return p_defaultValue;
	}
}

void Pluginx64::onLoad()
{
	_globalCvarManager = cvarManager;
	_globalGameWrapper = gameWrapper;

	m_bakkesPluginsMapInstaller.Initialize(cvarManager);
	static std::once_flag curlInitFlag;
	std::call_once(curlInitFlag, []() {
		curl_global_init(CURL_GLOBAL_DEFAULT);
		});

	g_pluginConfig.BakkesmodPath = gameWrapper->GetBakkesModPath().string() + "\\";
	IfNoPreviewImagePath = g_pluginConfig.BakkesmodPath + "data\\WorkshopMapLoader\\Search\\NoPreview.jpg";

	std::string RLWin64_Path = std::filesystem::current_path().string();
	RLCookedPCConsole_Path = RLWin64_Path.substr(0, RLWin64_Path.length() - 14) + "TAGame\\CookedPCConsole";

	std::string Data_WorkshopMapLoader_Path = g_pluginConfig.BakkesmodPath + "data\\WorkshopMapLoader\\";

	//Load display mode images
	MapsDisplayMode_Logo1_Image = std::make_shared<ImageWrapper>(Data_WorkshopMapLoader_Path + "logos/logo1.png", false, true);
	MapsDisplayMode_Logo2_Image = std::make_shared<ImageWrapper>(Data_WorkshopMapLoader_Path + "logos/logo2.png", false, true);
	MapsDisplayMode_Logo1_SelectedImage = std::make_shared<ImageWrapper>(Data_WorkshopMapLoader_Path + "logos/logo1_selected.png", false, true);
	MapsDisplayMode_Logo2_SelectedImage = std::make_shared<ImageWrapper>(Data_WorkshopMapLoader_Path + "logos/logo2_selected.png", false, true);

	LoadConfig();
}




std::string Pluginx64::getMutatorsCommandString()
{
	std::string mutatorsCommandString = "";

	for (auto mutator : mutators)
	{
		if (mutator->GetSelectedValue() != "")
		{
			mutatorsCommandString += mutator->GetSelectedValue() + ",";
		}
	}

	if (mutatorsCommandString.back() == ',')
	{
		mutatorsCommandString = mutatorsCommandString.substr(0, mutatorsCommandString.size() - 1);
	}

	return mutatorsCommandString;
}




//Local Maps

std::vector<std::string> Pluginx64::GetJSONLocalMapInfos(std::string jsonFilePath)
{
	std::vector<std::string> Infos;
	std::string Text;
	std::string line;
	std::ifstream myfile(jsonFilePath);

	if (myfile.is_open())
	{
		while (std::getline(myfile, line))
		{
			Text += line;
		}
		myfile.close();
	}

	//Parse response json
	Json::Value actualJson;
	Json::Reader reader;

	reader.parse(Text, actualJson);

	std::string MapTitle = actualJson["Title"].asString();
	std::string MapDescription = actualJson["Description"].asString();
	std::string MapAuthor = actualJson["Author"].asString();

	MapTitle.erase(std::remove(MapTitle.begin(), MapTitle.end(), '\n'), MapTitle.end()); //remove newlines
	MapDescription.erase(std::remove(MapDescription.begin(), MapDescription.end(), '\n'), MapDescription.end()); //remove newlines
	MapAuthor.erase(std::remove(MapAuthor.begin(), MapAuthor.end(), '\n'), MapAuthor.end()); //remove newlines

	Infos.push_back(MapTitle);
	Infos.push_back(MapDescription);
	Infos.push_back(MapAuthor);

	//{\"Title\":\"" + Title + "\",\"Author\":\"" + Author + "\",\"Description\":\"" + Description + "\",\"PreviewUrl\":\"" + PreviewUrl + "\"}

	return Infos;
}

void Pluginx64::RefreshMapsFunct(std::string mapsfolders)
{
	MapList.clear();

	std::vector<std::filesystem::path> MapsDirectories;

	for (const auto& dir : fs::directory_iterator(mapsfolders))
	{
		if (dir.is_directory())
		{
			MapsDirectories.push_back(dir.path());
		}
	}

	if (MapsDirectories.size() == 0) { cvarManager->log("No maps detected"); return; }

	for (int i = 0; i < MapsDirectories.size(); i++)
	{
		cvarManager->log("Checking files in : " + MapsDirectories.at(i).string() + "/");

		std::filesystem::path CurrentMapDirectory = MapsDirectories.at(i);
		Map map;
		map.Folder = MapsDirectories.at(i).string();


		renameFileToUPK(CurrentMapDirectory);		//rename the map udk to upk, for people that already had the plugin


		int nbFilesInDirectory = 0;
		//get the numbers of files in the current map directory
		for (const auto& file : fs::directory_iterator(CurrentMapDirectory))
		{
			nbFilesInDirectory++;
		}

		if (nbFilesInDirectory > 0)
		{
			int nbFiles = 0;
			bool hasFoundUPK = false;
			bool hasFoundPreview = false;
			bool hasFoundJSON = false;
			bool hasFoundZIP = false;
			for (const auto& file : fs::directory_iterator(CurrentMapDirectory))
			{
				std::string fileExtension = file.path().filename().extension().string();
				nbFiles++;



				if (!hasFoundJSON && fileExtension == ".json")
				{
					if (file.path().filename().string().substr(0, file.path().filename().string().length() - 5) == CurrentMapDirectory.filename().string())//if JSON file name == the map folder's name
					{
						map.JsonFile = file.path().string();
						hasFoundJSON = true;

						std::vector<std::string> MapInfosList = GetJSONLocalMapInfos(map.JsonFile);
						map.mapName = MapInfosList.at(0);
						map.mapDescription = MapInfosList.at(1);
						map.mapAuthor = MapInfosList.at(2);

						//cvarManager->log("Folder name  : " + CurrentMapDirectory.filename().string());
						cvarManager->log("JSON name  : " + file.path().filename().string());
					}
				}
				else
				{
					if (nbFiles == nbFilesInDirectory && hasFoundJSON == false)
					{
						map.JsonFile = "NoInfos";
						cvarManager->log("No json found in this folder");
					}
				}

				if ((!hasFoundPreview && fileExtension == ".png") || (!hasFoundPreview && fileExtension == ".jpg") || (!hasFoundPreview && fileExtension == ".jfif"))
				{
					map.PreviewImage = std::make_shared<ImageWrapper>(file.path(), false, true);
					map.isPreviewImageLoaded = true;
					cvarManager->log("Preview Loaded : " + file.path().string());
					hasFoundPreview = true;
				}
				else
				{
					if (nbFiles == nbFilesInDirectory && hasFoundPreview == false)
					{
						map.PreviewImage = std::make_shared<ImageWrapper>(IfNoPreviewImagePath, false, true); //if there is no preview image, it will load a red cross image
						map.isPreviewImageLoaded = true;
						cvarManager->log("No preview found in this folder");
					}
				}

				if (!hasFoundZIP && fileExtension == ".zip")
				{
					map.ZipFile = file.path();
					hasFoundZIP = true;
				}
				else
				{
					if (nbFiles == nbFilesInDirectory && hasFoundZIP == false)
					{
						map.ZipFile = "NoZipFound";
						cvarManager->log("No .zip file found in this folder : " + CurrentMapDirectory.string());
					}
				}


				if (!hasFoundUPK && fileExtension == ".upk")
				{
					map.UpkFile = file.path();
					hasFoundUPK = true;
				}
				else
				{
					if (nbFiles == nbFilesInDirectory && hasFoundUPK == false)
					{
						map.UpkFile = "NoUpkFound";
						cvarManager->log("No upk found in this folder : " + CurrentMapDirectory.string());
						cvarManager->log("You have to extract the files manually of this .zip : " + CurrentMapDirectory.string() + "/" + CurrentMapDirectory.filename().string() + ".zip");
					}
				}
			}
		}
		else       //if the folder is empty
		{
			cvarManager->log("Empty folder !");
			map.UpkFile = "EmptyFolder";
			map.ZipFile = "EmptyFolder";
			map.JsonFile = "EmptyFolder";
			map.PreviewImage = std::make_shared<ImageWrapper>(IfNoPreviewImagePath, false, true); //if there is no preview image, it will load a red cross image
			map.isPreviewImageLoaded = true;
		}


		MapList.push_back(map);
		cvarManager->log("");
	}


}

void Pluginx64::AddMapManually(std::string mapName, std::string mapAuthor, std::string mapDescription, std::filesystem::path mapsDirectoryPath, std::filesystem::path mapFilePath, std::filesystem::path imagePath)
{
	std::string mapDestinationFolder = "";
	std::string workshopSafeMapName = replace(mapName, *" ", *"_"); //replace spaces by underscores
	std::string specials[] = { "/", "\\", "?", ":", "*", "\"", "<", ">", "|", "-", "#" };
	for (auto special : specials)
	{
		eraseAll(workshopSafeMapName, special);
	}

	if (mapsDirectoryPath.string().back() == '/' || mapsDirectoryPath.string().back() == '\\')
	{
		mapDestinationFolder = mapsDirectoryPath.string() + workshopSafeMapName;
	}
	else  //if last character != /
	{
		mapDestinationFolder = mapsDirectoryPath.string() + "/" + workshopSafeMapName;
		//cvarManager->log("A slash has been added a the end of the path");
	}


	const bool useBatchFile = g_pluginConfig.UnzipMethod == "Bat";
	const PluginTexts texts = g_pluginTexts; //a copy: the language can change while the task runs

	//copying and extracting can take a while for big maps, so it runs in the background and the list refreshes when it's done
	StartMapTask(g_pluginTexts.MapTaskAddingText, true, [=, this]() -> std::string {
		if (!Utils::IsMapFileOrZip(mapFilePath))
			return texts.WrongMapFileText;
		if (workshopSafeMapName.empty())
			return texts.FieldEmptyText;

		std::error_code errorCode;
		if (fs::exists(mapDestinationFolder, errorCode))
			return texts.MapAlreadyExistsText;

		fs::create_directory(mapDestinationFolder, errorCode); //fails in a folder the game isn't allowed to write to
		if (errorCode)
			return texts.MapFolderErrorText + errorCode.message();
		cvarManager->log("Directory Created : " + mapDestinationFolder);

		const fs::path newMapFilePath = fs::path(mapDestinationFolder) / mapFilePath.filename();
		fs::copy_file(mapFilePath, newMapFilePath, errorCode); //copy the map zip (or map file) to the map directory
		if (errorCode)
		{
			const std::string copyError = errorCode.message();
			fs::remove_all(mapDestinationFolder, errorCode);
			return texts.MapCopyErrorText + copyError;
		}
		cvarManager->log("Map pasted : " + newMapFilePath.string());

		CreateJSONLocalWorkshopInfos(workshopSafeMapName, mapDestinationFolder + "/", mapName, mapAuthor, mapDescription, "");
		cvarManager->log("JSON Created : " + mapDestinationFolder + "/" + workshopSafeMapName + ".json");

		if (!imagePath.empty() && Utils::DirectoryOrFileExists(imagePath))
		{
			fs::copy_file(imagePath, fs::path(mapDestinationFolder) / imagePath.filename(), errorCode); //copy preview to map directory
			cvarManager->log(errorCode ? "Couldn't paste the preview : " + errorCode.message() : "Preview pasted : " + imagePath.filename().string());
		}

		if (Utils::HasExtension(newMapFilePath, { L".zip" }))
		{
			const std::string extractError = ExtractMapZip(newMapFilePath, mapDestinationFolder, useBatchFile, texts);
			if (!extractError.empty())
				return extractError; //the folder stays with its zip, so the map shows up as not extracted and can be extracted from the list
		}

		renameFileToUPK(mapDestinationFolder);
		cvarManager->log(mapName + " added successfully!");
		return "";
		});
}

void Pluginx64::StartMapTask(const std::string& workingText, bool addsMap, std::function<std::string()> task)
{
	if (m_mapTaskRunning)
		return;
	if (m_mapTaskThread.joinable())
		m_mapTaskThread.join();

	m_mapTaskWorkingText = workingText;
	m_mapTaskAddsMap = addsMap;
	m_mapTaskError.clear();
	m_mapTaskFinished = false;
	m_mapTaskRunning = true;
	m_mapTaskOpenPopup = true;

	m_mapTaskThread = std::thread([this, task]() {
		std::string error;
		try
		{
			error = task();
		}
		catch (const std::exception& ex)
		{
			error = ex.what();
		}
		if (!error.empty())
			cvarManager->log("Map task failed : " + error);

		m_mapTaskError = error;
		m_mapTaskRunning = false;
		m_mapTaskFinished = true;
		});
}

void Pluginx64::ExtractMapInBackground(const Map& map, bool useBatchFile)
{
	const fs::path zipPath = map.ZipFile;
	const fs::path mapFolder = map.Folder;

	const PluginTexts texts = g_pluginTexts; //a copy: the language can change while the task runs

	StartMapTask(g_pluginTexts.MapTaskExtractingText, false, [this, zipPath, mapFolder, useBatchFile, texts]() -> std::string {
		const std::string extractError = ExtractMapZip(zipPath, mapFolder, useBatchFile, texts);
		if (extractError.empty())
			renameFileToUPK(mapFolder);
		return extractError;
		});
}

std::string Pluginx64::ExtractMapZip(const std::filesystem::path& zipPath, const std::filesystem::path& mapFolder, bool useBatchFile, const PluginTexts& texts)
{
	auto hasMapFile = [](const fs::path& folder)
	{
		std::error_code errorCode;
		for (fs::directory_iterator it(folder, errorCode), end; !errorCode && it != end; it.increment(errorCode))
		{
			if (it->is_regular_file(errorCode) && Utils::HasExtension(it->path(), { L".upk", L".udk" }))
				return true;
		}
		return false;
	};

	//the folders that hold a map file, for zips that keep their map inside a folder
	auto subfoldersWithMap = [&hasMapFile](const fs::path& folder)
	{
		std::vector<fs::path> subfolders;
		std::error_code errorCode;
		for (fs::directory_iterator it(folder, errorCode), end; !errorCode && it != end; it.increment(errorCode))
		{
			if (it->is_directory(errorCode) && hasMapFile(it->path()))
				subfolders.push_back(it->path());
		}
		return subfolders;
	};

	std::string extractError;
	if (!Utils::ExtractZip(zipPath, mapFolder, useBatchFile, g_pluginConfig.BakkesmodPath, extractError, &m_unloading))
	{
		cvarManager->log("Extraction failed : " + extractError);
		return texts.ExtractFailedText + "\n" + extractError;
	}

	//PowerShell is done when it returns, but the batch file's extraction can still be copying when its script returns
	for (int attempt = 0; useBatchFile && attempt < 30 && !m_unloading && !hasMapFile(mapFolder) && subfoldersWithMap(mapFolder).empty(); attempt++)
		Sleep(500);

	if (!hasMapFile(mapFolder))
	{
		const std::vector<fs::path> wrappers = subfoldersWithMap(mapFolder);
		if (wrappers.empty())
			return texts.NoMapInZipText;

		if (wrappers.size() == 1)
		{
			//the map is inside one folder of the zip: move that folder's content up next to the zip
			std::error_code errorCode;
			std::vector<fs::path> wrappedEntries;
			for (fs::directory_iterator it(wrappers[0], errorCode), end; !errorCode && it != end; it.increment(errorCode))
				wrappedEntries.push_back(it->path());
			for (const fs::path& entry : wrappedEntries)
			{
				std::error_code moveError;
				fs::rename(entry, mapFolder / entry.filename(), moveError);
			}
			fs::remove(wrappers[0], errorCode); //only removed when everything moved
		}
		//with maps in several folders nothing is moved, the list shows the folder as holding several maps
	}

	cvarManager->log("File Extracted");
	return "";
}

void Pluginx64::renderMapTaskPopups()
{
	if (m_mapTaskFinished.exchange(false))
	{
		if (m_mapTaskThread.joinable())
			m_mapTaskThread.join();

		RefreshMapsFunct(g_pluginConfig.MapsFolderPathBuffer);

		if (!m_mapTaskError.empty())
			ImGui::OpenPopup("##MapTaskError");
		else if (m_mapTaskAddsMap)
			AddedMapSccuessfully = true; //shows "Map added successfully !" on the next frame
	}

	if (m_mapTaskOpenPopup)
	{
		m_mapTaskOpenPopup = false;
		if (m_mapTaskRunning)
			ImGui::OpenPopup("##MapTaskWorking");
	}

	if (ImGui::BeginPopupModal("##MapTaskWorking", NULL, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar))
	{
		static const char* dots[] = { "", ".", "..", "..." };
		ImGui::TextUnformatted(m_mapTaskWorkingText.c_str());
		ImGui::SameLine(0.f, 0.f);
		ImGui::TextUnformatted(dots[static_cast<int>(ImGui::GetTime() * 3.0) % 4]);
		ImGui::NewLine();
		ImGui::TextDisabled("%s", g_pluginTexts.MapTaskBackgroundText.c_str());

		if (!m_mapTaskRunning)
			ImGui::CloseCurrentPopup();
		ImGui::EndPopup();
	}

	if (ImGui::BeginPopupModal("##MapTaskError", NULL, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar))
	{
		ImGui::TextUnformatted(m_mapTaskError.c_str());
		ImGui::NewLine();

		CenterNexIMGUItItem(100.f);
		if (ImGui::Button("OK", ImVec2(100.f, 25.f)))
		{
			ImGui::CloseCurrentPopup();
		}
		ImGui::EndPopup();
	}
}




//Download Utils

void Pluginx64::CreateJSONLocalWorkshopInfos(std::string jsonFileName, std::string workshopMapPath, std::string mapTitle, std::string mapAuthor,
	std::string mapDescription, std::string mapPreviewUrl)
{
	std::string filename = workshopMapPath + jsonFileName + ".json";
	std::ofstream JSONFile(filename);

	//written with jsoncpp so quotes and backslashes in a name or description stay valid json
	Json::Value infos;
	infos["Title"] = mapTitle;
	infos["Author"] = mapAuthor;
	infos["Description"] = mapDescription;
	infos["PreviewUrl"] = mapPreviewUrl;

	Json::StreamWriterBuilder writer;
	writer["indentation"] = "";
	writer["emitUTF8"] = true;
	JSONFile << Json::writeString(writer, infos);
	JSONFile.close();
}

//Quick search ctrl+f
std::vector<Map> Pluginx64::QuickSearch_GetMapList(std::string keyWord)
{
	std::vector<Map> List;
	for (auto map : MapList)
	{
		std::string mapName = map.mapName;

		std::transform(mapName.begin(), mapName.end(), mapName.begin(), ::tolower); //transform a string to lowercase
		std::transform(keyWord.begin(), keyWord.end(), keyWord.begin(), ::tolower); //transform a string to lowercase

		if (mapName.find(keyWord) != std::string::npos) //if keyWord is in the mapNameToLower
		{
			List.push_back(map);
		}
	}
	return List;
}




//Textures

namespace
{
	//The textures zip is hosted as an asset of this repository's "workshop-textures" release.
	//TexturesDownloadUrl in workshopmaploader.cfg replaces it, for a mirror or for testing
	const char* DefaultTexturesDownloadUrl = "https://github.com/Vyncc/Workshop-Map-Loader-Downloader/releases/download/workshop-textures/Workshop-textures.zip";

	bool StartsLikeAZip(const std::filesystem::path& p_path)
	{
		std::ifstream file(p_path, std::ios::binary);
		char signature[4] = {};
		return file.read(signature, 4) && signature[0] == 'P' && signature[1] == 'K' && signature[2] == 3 && signature[3] == 4;
	}

	std::vector<std::string> FindMissingTextures(const std::vector<std::string>& p_textureFiles, const std::filesystem::path& p_cookedFolder)
	{
		std::vector<std::string> missingFiles;
		for (const std::string& textureFile : p_textureFiles)
		{
			if (!Utils::DirectoryOrFileExists(p_cookedFolder / textureFile))
				missingFiles.push_back(textureFile);
		}
		return missingFiles;
	}
}

void Pluginx64::DownloadWorkshopTextures()
{
	bool keptExtracted = false;
	std::string error;
	try
	{
		error = InstallWorkshopTextures(keptExtracted);
	}
	catch (const std::exception& ex)
	{
		error = ex.what();
	}

	if (!error.empty())
		cvarManager->log("Workshop textures : " + error);
	else
		cvarManager->log("Workshop textures installed");

	m_texturesError = error;
	m_texturesKeptExtracted = keptExtracted;
	m_texturesInstalling = false;
	IsDownloading_WorkshopTextures = false;
	m_texturesFinished = true;
}

std::filesystem::path Pluginx64::GetTexturesExtractFolder()
{
	return fs::path(g_pluginConfig.BakkesmodPath) / "data" / "WorkshopMapLoader" / "temp" / "Textures";
}

std::string Pluginx64::InstallWorkshopTextures(bool& keptExtracted)
{
	const fs::path dataFolder = fs::path(g_pluginConfig.BakkesmodPath) / "data" / "WorkshopMapLoader";
	const fs::path zipPath = dataFolder / "Textures.zip";
	const fs::path partPath = dataFolder / "Textures.zip.part";
	const fs::path extractFolder = GetTexturesExtractFolder();
	std::error_code errorCode;

	//a Textures.zip from an earlier try is reused only if it really is a zip (the old download saved error pages as Textures.zip)
	if (Utils::DirectoryOrFileExists(zipPath) && !StartsLikeAZip(zipPath))
	{
		cvarManager->log("Textures.zip isn't a zip, downloading it again");
		fs::remove(zipPath, errorCode);
	}

	if (!Utils::DirectoryOrFileExists(zipPath))
	{
		const std::string url = m_texturesUrl;
		cvarManager->log("Starting download : Workshop Textures from " + url);

		std::ofstream output(partPath, std::ios::binary | std::ios::trunc);
		if (!output)
			return m_texturesTexts.DLTDownloadFailedText + "can't write " + partPath.string();

		CURL* curl = curl_easy_init();
		if (!curl)
			return m_texturesTexts.DLTDownloadFailedText + "curl couldn't start";

		curl_write_callback writeToFile = [](char* data, size_t size, size_t count, void* userData) -> size_t
		{
			std::ofstream* file = static_cast<std::ofstream*>(userData);
			file->write(data, size * count);
			return file->good() ? size * count : 0;
		};
		curl_xferinfo_callback onProgress = [](void* userData, curl_off_t total, curl_off_t downloaded, curl_off_t, curl_off_t) -> int
		{
			Pluginx64* plugin = static_cast<Pluginx64*>(userData);
			plugin->Download_Textrures_Progress = downloaded;
			if (total > 0)
				plugin->m_texturesDownloadTotal = total;
			return plugin->m_unloading ? 1 : 0; //stop when the plugin unloads
		};

		char curlError[CURL_ERROR_SIZE] = {};
		const std::string userAgent = "WorkshopMapLoader/" + PluginVersion;
		curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
		curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L); //GitHub release links redirect to the file
		curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L);
		curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 15L);
		curl_easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, 1024L); //give up if it stays under 1 KB/s for a minute
		curl_easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, 60L);
		curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
		curl_easy_setopt(curl, CURLOPT_USERAGENT, userAgent.c_str());
		curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, curlError);
		curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeToFile);
		curl_easy_setopt(curl, CURLOPT_WRITEDATA, &output);
		curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
		curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, onProgress);
		curl_easy_setopt(curl, CURLOPT_XFERINFODATA, this);

		const CURLcode result = curl_easy_perform(curl);
		long responseCode = 0;
		curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &responseCode);
		curl_easy_cleanup(curl);
		output.close();

		std::string downloadError;
		if (result != CURLE_OK)
			downloadError = curlError[0] ? curlError : curl_easy_strerror(result);
		else if (responseCode < 200 || responseCode >= 300)
			downloadError = m_texturesTexts.DLTServerAnsweredText + std::to_string(responseCode);
		else if (!StartsLikeAZip(partPath))
			downloadError = m_texturesTexts.DLTNotAZipText;

		if (!downloadError.empty())
		{
			fs::remove(partPath, errorCode); //nothing half-downloaded or wrong is kept, so the next try starts clean
			return m_texturesTexts.DLTDownloadFailedText + downloadError;
		}

		fs::remove(zipPath, errorCode);
		fs::rename(partPath, zipPath, errorCode);
		if (errorCode)
			return m_texturesTexts.DLTDownloadFailedText + errorCode.message();
		cvarManager->log("Textures downloaded : " + zipPath.string());
	}

	m_texturesInstalling = true;

	//extracted next to the plugin's data first, then only the texture files are copied into the game's folder
	fs::remove_all(extractFolder, errorCode);
	std::string extractError;
	const bool extracted = Utils::ExtractZip(zipPath, extractFolder, m_texturesUseBatchFile, g_pluginConfig.BakkesmodPath, extractError, &m_unloading);

	auto findExtracted = [&extractFolder](const std::string& fileName) -> fs::path
	{
		std::error_code iterationError;
		for (fs::recursive_directory_iterator it(extractFolder, iterationError), end; !iterationError && it != end; it.increment(iterationError))
		{
			if (it->is_regular_file(iterationError) && _wcsicmp(it->path().filename().wstring().c_str(), fs::path(fileName).wstring().c_str()) == 0)
				return it->path();
		}
		return {};
	};

	//the batch file's extraction can still be copying when its script returns
	for (int attempt = 0; extracted && attempt < 30 && !m_unloading && findExtracted(WorkshopTexturesFilesList.back()).empty(); attempt++)
		Sleep(500);

	std::vector<std::string> notInZip;
	for (const std::string& textureFile : WorkshopTexturesFilesList)
	{
		if (findExtracted(textureFile).empty())
			notInZip.push_back(textureFile);
	}

	if (!extracted || notInZip.size() == WorkshopTexturesFilesList.size())
	{
		//most likely a broken zip: removed so the next try downloads it again
		fs::remove(zipPath, errorCode);
		fs::remove_all(extractFolder, errorCode);
		return m_texturesTexts.DLTExtractFailedText + (extractError.empty() ? "" : "\n" + extractError);
	}

	std::string copyError;
	for (const std::string& textureFile : WorkshopTexturesFilesList)
	{
		const fs::path destination = RLCookedPCConsole_Path / textureFile;
		const fs::path source = findExtracted(textureFile);
		if (source.empty() || Utils::DirectoryOrFileExists(destination))
			continue; //files already in the game folder are left as they are

		fs::copy_file(source, destination, errorCode);
		if (errorCode && copyError.empty())
			copyError = textureFile + " : " + errorCode.message();
	}

	const std::vector<std::string> stillMissing = FindMissingTextures(WorkshopTexturesFilesList, RLCookedPCConsole_Path);
	if (stillMissing.empty())
	{
		fs::remove_all(extractFolder, errorCode);
		return "";
	}

	std::string missingList;
	for (const std::string& textureFile : stillMissing)
		missingList += (missingList.empty() ? "" : ", ") + textureFile;

	if (!copyError.empty())
	{
		keptExtracted = true; //so they can be copied by hand
		return m_texturesTexts.DLTCopyFailedText + "\n" + copyError;
	}

	fs::remove_all(extractFolder, errorCode);
	return m_texturesTexts.DLTMissingInZipText + missingList;
}

void Pluginx64::StartTexturesDownload()
{
	if (IsDownloading_WorkshopTextures)
		return;
	if (m_texturesThread.joinable())
		m_texturesThread.join();

	m_texturesError.clear();
	m_texturesKeptExtracted = false;
	m_texturesFinished = false;
	m_texturesInstalling = false;
	Download_Textrures_Progress = 0;
	m_texturesDownloadTotal = 0;

	//copies the thread reads instead of the settings, which the menu can change during the download
	m_texturesTexts = g_pluginTexts;
	m_texturesUrl = g_pluginConfig.TexturesDownloadUrl.empty() ? DefaultTexturesDownloadUrl : g_pluginConfig.TexturesDownloadUrl;
	m_texturesUseBatchFile = g_pluginConfig.UnzipMethod == "Bat";

	IsDownloading_WorkshopTextures = true;
	m_texturesThread = std::thread(&Pluginx64::DownloadWorkshopTextures, this);
}

void Pluginx64::UpdateTexturesDownload()
{
	if (!m_texturesFinished.exchange(false))
		return;

	if (m_texturesThread.joinable())
		m_texturesThread.join();

	m_missingTexturesChecked = false; //check the game folder again now
	if (!m_texturesError.empty())
		DownloadTexturesBool = true; //opens the textures popup, which shows what went wrong
}

std::vector<std::string> Pluginx64::CheckExist_TexturesFiles()
{
	const auto now = std::chrono::steady_clock::now();
	if (!m_missingTexturesChecked || now - m_missingTexturesCheckTime > std::chrono::seconds(2))
	{
		m_missingTextures = FindMissingTextures(WorkshopTexturesFilesList, RLCookedPCConsole_Path);
		m_missingTexturesChecked = true;
		m_missingTexturesCheckTime = now;
	}

	return m_missingTextures;
}



//Utils

std::string Pluginx64::replace(std::string s, char c1, char c2)
{
	int l = s.length();

	// loop to traverse in the string 
	for (int i = 0; i < l; i++)
	{
		// check for c1 and replace 
		if (s[i] == c1)
			s[i] = c2;
	}
	return s;
}

std::vector<std::string> Pluginx64::FindAllSubstringInAString(std::string texte, std::string beginString, std::string endString)
{
	std::vector<std::string> List;
	std::vector<std::size_t> IndexPos;

	int occurrences = 0;
	std::string::size_type posBegin = 0;
	std::string s = texte;
	std::string BeginTarget = beginString;

	while ((posBegin = s.find(BeginTarget, posBegin)) != std::string::npos)
	{
		++occurrences;
		IndexPos.push_back(posBegin);
		posBegin += BeginTarget.length();
	}

	for (int i = 0; i < IndexPos.size(); i++)
	{
		s = texte;
		s.erase(0, IndexPos.at(i));

		std::string resultString = s.substr(beginString.length(), s.find(endString) - beginString.length());
		//std::cout << "Resultat : " + resultString << std::endl;
		List.push_back(resultString);
		//std::cout << std::endl;
	}
	return List;
}

std::string Pluginx64::UdkInDirectory(std::string dirPath)
{
	for (const auto& file : fs::directory_iterator(dirPath))
	{
		if (file.path().extension().string() == ".udk" || file.path().extension().string() == ".upk")
		{
			//cvarManager->log(file.path().string());
			return file.path().string();
		}
	}
	return "Null";
}

void Pluginx64::renameFileToUPK(std::filesystem::path filePath)
{
	for (std::string texture : WorkshopTexturesFilesList)
	{
		if (filePath.filename().string() == texture)
			return;
	}

	std::string UDKPath = UdkInDirectory(filePath.string());
	if (UDKPath == "Null")
	{
		cvarManager->log("[ERROR] File \"" + filePath.string() + "\" not found!");
		return;
	}

	cvarManager->log("udk file : " + UDKPath);

	std::filesystem::path oldPath = UDKPath;
	std::filesystem::path newPath = oldPath;
	newPath.replace_extension(".upk");
	rename(oldPath.string().c_str(), newPath.string().c_str());

	cvarManager->log("file renamed : " + newPath.string());

	if (g_pluginConfig.EnableAntiFreezeFix)
	{
		//This is to fix the crashing issues when loading maps
		//What it does ? it only renames the map, that's what fixes the crashing issue actually, wtf Psyonix?????
		if (UDKPath.find("_antifreeze") != std::string::npos)
		{
			std::string oldUDKPath = UDKPath;
			eraseAll(UDKPath, "_antifreeze");

			/*cvarManager->log("oldUDKPath : " + oldUDKPath);
			cvarManager->log("UDKPath : " + UDKPath);*/

			if (rename(oldUDKPath.c_str(), UDKPath.c_str()) != 0)
				cvarManager->log("Error renaming file");
			else
				cvarManager->log("File renamed successfully");
		}
		else
		{
			std::string UPKPath_antifreeze = UDKPath.substr(0, UDKPath.length() - 4) + "_antifreeze.upk";

			/*cvarManager->log("UPKPath_antifreeze : " + UPKPath_antifreeze);
			cvarManager->log("UDKPath : " + UDKPath);*/

			if (rename(UDKPath.c_str(), UPKPath_antifreeze.c_str()) != 0)
				cvarManager->log("Error renaming file for antifreeze");
			else
				cvarManager->log("File renamed successfully for antifreeze");
		}
	}
}

void Pluginx64::SaveInCFG()
{
	std::string filename = g_pluginConfig.BakkesmodPath + "data\\WorkshopMapLoader\\workshopmaploader.cfg";
	std::ofstream CFGFile(filename);

	CFGFile << "MapsFolderPath = \"" + std::string(g_pluginConfig.MapsFolderPathBuffer) + "\"\n";
	CFGFile << "Language = \"" + std::to_string(g_pluginConfig.Language) + "\"\n";
	CFGFile << "UnzipMethod = \"" + g_pluginConfig.UnzipMethod + "\"\n";
	CFGFile << "HasSeeNewUpdateAlert = \"" + std::to_string(g_pluginConfig.HasSeeNewUpdateAlert) + "\"\n";
	CFGFile << "dontask = \"" + std::to_string(g_pluginConfig.DontAsk) + "\"\n";
	CFGFile << "MapsDisplayMode = \"" + std::to_string(g_pluginConfig.MapsDisplayMode) + "\"\n";
	CFGFile << "nbTilesPerLine = \"" + std::to_string(g_pluginConfig.NbTilesPerLine) + "\"\n";
	CFGFile << "PluginVersion = \"" + PluginVersion + "\"\n";
	CFGFile << "EnableAntiFreezeFix = \"" + std::to_string(g_pluginConfig.EnableAntiFreezeFix) + "\"\n";
	if (!g_pluginConfig.TexturesDownloadUrl.empty()) //only written when someone set it, the plugin's default link is used otherwise
		CFGFile << "TexturesDownloadUrl = \"" + g_pluginConfig.TexturesDownloadUrl + "\"\n";

	CFGFile.close();
	cvarManager->log("Saved in cfg");
}

void Pluginx64::LoadConfig()
{
	const std::string configFilePath = g_pluginConfig.BakkesmodPath + "data\\WorkshopMapLoader\\workshopmaploader.cfg";
	const std::string defaultMapsFolderPath = (RLCookedPCConsole_Path / "mods").string();
	std::unordered_map<std::string, std::string> configValues;
	std::string line;
	std::ifstream configFile(configFilePath);
	const bool configExists = configFile.is_open();

	g_pluginConfig.MapsFolderPath = defaultMapsFolderPath;
	g_pluginConfig.Language = false;
	g_pluginConfig.UnzipMethod = "Powershell";
	g_pluginConfig.HasSeeNewUpdateAlert = false;
	g_pluginConfig.DontAsk = 0;
	g_pluginConfig.MapsDisplayMode = 0;
	g_pluginConfig.NbTilesPerLine = 6;
	g_pluginConfig.EnableAntiFreezeFix = false;
	g_pluginConfig.TexturesDownloadUrl.clear();

	if(configExists)
	{
		while(std::getline(configFile, line))
		{
			line = TrimConfigValue(line);
			if(line.empty() || line[0] == '#' || line[0] == ';' || line.rfind("//", 0) == 0)
				continue;

			const size_t separatorPosition = line.find('=');
			if(separatorPosition == std::string::npos)
				continue;

			const std::string key = ToLowerConfigValue(TrimConfigValue(line.substr(0, separatorPosition)));
			std::string value = TrimConfigValue(line.substr(separatorPosition + 1));
			if(value.size() >= 2 && ((value.front() == '"' && value.back() == '"') || (value.front() == '\'' && value.back() == '\'')))
				value = value.substr(1, value.size() - 2);

			if(!key.empty())
				configValues[key] = value;
		}

		configFile.close();

		if(configValues.count("mapsfolderpath") && !TrimConfigValue(configValues["mapsfolderpath"]).empty())
			g_pluginConfig.MapsFolderPath = TrimConfigValue(configValues["mapsfolderpath"]);

		if(configValues.count("language"))
			g_pluginConfig.Language = ParseConfigBool(configValues["language"], g_pluginConfig.Language);
		if(configValues.count("hasseenewupdatealert"))
			g_pluginConfig.HasSeeNewUpdateAlert = ParseConfigBool(configValues["hasseenewupdatealert"], g_pluginConfig.HasSeeNewUpdateAlert);
		if(configValues.count("dontask"))
			g_pluginConfig.DontAsk = ParseConfigInt(configValues["dontask"], g_pluginConfig.DontAsk, 0, 1);
		if(configValues.count("mapsdisplaymode"))
			g_pluginConfig.MapsDisplayMode = ParseConfigInt(configValues["mapsdisplaymode"], g_pluginConfig.MapsDisplayMode, 0, 1);
		if(configValues.count("nbtilesperline"))
			g_pluginConfig.NbTilesPerLine = ParseConfigInt(configValues["nbtilesperline"], g_pluginConfig.NbTilesPerLine, 2, 14);
		if(configValues.count("enableantifreezefix"))
			g_pluginConfig.EnableAntiFreezeFix = ParseConfigBool(configValues["enableantifreezefix"], g_pluginConfig.EnableAntiFreezeFix);
		if(configValues.count("texturesdownloadurl"))
			g_pluginConfig.TexturesDownloadUrl = TrimConfigValue(configValues["texturesdownloadurl"]);

		if(configValues.count("unzipmethod"))
		{
			const std::string method = ToLowerConfigValue(TrimConfigValue(configValues["unzipmethod"]));
			if(method == "bat" || method == "batch" || method == "1")
				g_pluginConfig.UnzipMethod = "Bat";
			else if(method == "powershell" || method == "0")
				g_pluginConfig.UnzipMethod = "Powershell";
		}

		if(!configValues.count("pluginversion") || configValues["pluginversion"] != PluginVersion)
			g_pluginConfig.HasSeeNewUpdateAlert = false;
	}
	else
		cvarManager->log(configFilePath + " doesn't exist");

	if(g_pluginConfig.MapsFolderPath == defaultMapsFolderPath && !Utils::DirectoryOrFileExists(defaultMapsFolderPath))
	{
		try
		{
			fs::create_directories(defaultMapsFolderPath);
		}
		catch(const std::exception& p_exception)
		{
			cvarManager->log(p_exception.what());
		}
	}

	strncpy(g_pluginConfig.MapsFolderPathBuffer, g_pluginConfig.MapsFolderPath.c_str(), IM_ARRAYSIZE(g_pluginConfig.MapsFolderPathBuffer) - 1);
	g_pluginConfig.MapsFolderPathBuffer[IM_ARRAYSIZE(g_pluginConfig.MapsFolderPathBuffer) - 1] = '\0';
	cvarManager->log("Workshop Maps Folder : " + g_pluginConfig.MapsFolderPath);

	if(!configExists)
		SaveInCFG();

	g_pluginTexts.SetLanguage(g_pluginConfig.Language);
}

bool Pluginx64::FileIsInDirectoryRecursive(std::string dirPath, std::string filename)
{
	for (const auto& dir : fs::directory_iterator(dirPath))
	{
		if (dir.is_directory())
		{
			for (const auto& file : fs::recursive_directory_iterator(dir.path()))
				if (!file.is_directory() && file.path().filename().string() == filename)
				{
					return true;
				}
		}
	}
	return false;
}

float Pluginx64::DoRatio(float x, float y)
{
	float result = x / y;
	return result;
}

//https://www.geeksforgeeks.org/html-parser-in-c-cpp/
void Pluginx64::CleanHTML(std::string& S)
{
	if (S == "")
		return;
	// Store the length of the
	// input string
	int n = S.length();
	int start = 0, end = 0;

	while (end != n - 1)
	{
		n = S.length();
		// Traverse the string
		for (int i = 0; i < n; i++) {
			// If S[i] is '>', update
			// start to i+1 and break
			if (S[i] == '<') {
				start = i;
				break;
			}
			if (i == n - 1)
			{
				return;
			}
		}

		// Remove the blank space
		while (S[start] == ' ') {
			start++;
		}

		// Traverse the string
		for (int i = start; i < n; i++) {
			// If S[i] is '<', update
			// end to i-1 and break
			if (S[i] == '>') {
				end = i;
				break;
			}
		}

		std::string result;
		// Print the characters in the
		// range [start, end]
		for (int j = start; j <= end; j++) {
			result += S[j];
		}

		//cvarManager->log("parser result : " + result);
		if (result == "<br>")
		{
			S.replace(start, (end + 1) - start, "\n");
		}
		else
		{
			S.erase(start, (end + 1) - start);
		}

	}

}

//https://stackoverflow.com/questions/3418231/replace-part-of-a-string-with-another-string
void Pluginx64::replaceAll(std::string& str, const std::string& from, const std::string& to) {
	if (from.empty())
		return;
	size_t start_pos = 0;
	while ((start_pos = str.find(from, start_pos)) != std::string::npos) {
		str.replace(start_pos, from.length(), to);
		start_pos += to.length(); // In case 'to' contains 'from', like replacing 'x' with 'yx'
	}
}

void Pluginx64::eraseAll(std::string& str, const std::string& from) {
	if (from.empty())
		return;
	size_t start_pos = 0;
	while ((start_pos = str.find(from, start_pos)) != std::string::npos) {
		str.erase(start_pos, from.length());
	}
}

std::vector<std::string> Pluginx64::GetDrives()
{
	std::vector<std::string> Drives;
	int iCounter = 0;
	int iASCIILetter = (int)'a';

	DWORD dwDrivesMask = GetLogicalDrives();

	if (dwDrivesMask == 0) {
		printf("Failed to acquire mask of drives.\n");
		exit(EXIT_FAILURE);
	}

	printf("Drives available:\n");
	//extract the drives from the mask using 
	//logical and-ing with & and bitshift operator <<
	while (iCounter < 24) {
		if (dwDrivesMask & (1 << iCounter)) {
			printf("%c:\\ \n", iASCIILetter + iCounter);
			char driveLetter = iASCIILetter + iCounter;
			std::string str(1, driveLetter);
			Drives.push_back(str);
		}
		iCounter++;
	}
	return Drives;
}





void Pluginx64::onUnload()
{
	m_unloading = true; //stops a running extraction instead of waiting for it
	if (m_mapTaskThread.joinable())
		m_mapTaskThread.join();
	if (m_texturesThread.joinable())
		m_texturesThread.join(); //the download stops on its next progress callback

	m_bakkesPluginsMapInstaller.Shutdown();
}
