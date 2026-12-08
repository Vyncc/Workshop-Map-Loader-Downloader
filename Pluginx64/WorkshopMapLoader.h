#pragma once

#include "bakkesmod/plugin/bakkesmodplugin.h"
#include "bakkesmod/plugin/pluginwindow.h"
#include "bakkesmod/plugin/PluginSettingsWindow.h"

#include "BakkesPluginsMapInstaller.h"

struct Map
{
	std::string mapName;
	std::string mapDescription;
	std::string mapAuthor;

	std::filesystem::path Folder; //Map folder
	std::filesystem::path UpkFile; //Map(.upk) in the map directory
	std::filesystem::path ZipFile; //Map(.zip) in the map directory
	std::string JsonFile; //.json file found in the map directory
	std::shared_ptr<ImageWrapper> PreviewImage;
	bool isPreviewImageLoaded;
};

struct GameSetting
{
	std::string Name;
	int selectedValue = 0;
	std::vector<std::string> DisplayValuesNames;
	std::vector<std::string> Values;

	std::string GetSelectedValue() { return Values[selectedValue]; }
};

class Pluginx64 : public BakkesMod::Plugin::BakkesModPlugin, public BakkesMod::Plugin::PluginWindow, public BakkesMod::Plugin::PluginSettingsWindow
{
public:
	virtual void onLoad();
	virtual void onUnload();

	//Custom Game
	int nbPlayers = 6; //choose number of players in the server
	std::string getMutatorsCommandString();

public:
	/*MIT License

		Copyright (c) 2020 Stanbroek

		Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"),
		to dealin the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense,
		and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

		The above copyright notice and this permission notice shall be included in all
		copies or substantial portions of the Software.

		THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
		FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
		WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
	*/

	std::shared_ptr<GameSetting> gameModes =
		std::make_shared<GameSetting>(GameSetting({
		"GameModes", 0,
		{ "Soccar", "Hoops", "Snow Day", "Rumble", "Dropshot", "Heatseeker", "Gridiron" },
		{ "TAGame.GameInfo_Soccar_TA", "TAGame.GameInfo_Basketball_TA", "TAGame.Gameinfo_Hockey_TA", "TAGame.GameInfo_Items_TA", "TAGame.GameInfo_Breakout_TA", "TAGame.GameInfo_GodBall_TA", "TAGame.GameInfo_Football_TA" } }));


	std::vector<std::shared_ptr<GameSetting>> mutators =
	{
		std::make_shared<GameSetting>(GameSetting({
			"Free Play", 0,
			{"Disable Freeplay", "Enable Freeplay"},
			{"", "FreePlay"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Match Duration", 0,
			{"5 Minutes",  "10 Minutes", "20 Minutes", "Unlimited"},
			{"", "10Minutes",  "20Minutes",  "UnlimitedTime"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Max Score", 0,
			{"Default", "1 Goal", "3 Goals", "5 Goals", "7 Goals", "Unlimited"},
			{"", "Max1", "Max3", "Max5", "Max7", "UnlimitedScore"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Overtime", 0,
			{"Unlimited", "+5 Max, First Score", "+5 Max, Random Team"},
			{"", "Overtime5MinutesFirstScore", "Overtime5MinutesRandom"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Max Time Limit", 0,
			{"Default", "11 Minutes"},
			{"", "MaxTime11Minutes"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Series Length", 0,
			{"Unlimited", "3 Games", "5 Games", "7 Games"},
			{"", "3Games", "5Games", "7Games" } })),
		std::make_shared<GameSetting>(GameSetting({
			"Game Speed", 0,
			{"Default", "Slo-mo", "Time Warp"},
			{"", "SloMoGameSpeed", "SloMoDistanceBall"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Ball Max Speed", 0,
			{"Default", "Slow", "Fast", "Super Fast"},
			{"", "SlowBall", "FastBall", "SuperFastBall"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Ball Type", 0,
			{"Default", "Cube", "Puck", "BasketBall", "BeachBall", "Anniversary", "HauntedBall"},
			{"", "Ball_CubeBall", "Ball_Puck", "Ball_BasketBall", "Ball_BeachBall", "Ball_Anniversary", "Ball_Haunted"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Ball Gravity", 0,
			{"Default", "Low", "High", "Super High"},
			{"", "LowGravityBall", "HighGravityBall", "SuperGravityBall"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Ball Physics", 0,
			{ "Default", "Light", "Heavy", "Super Light", "CurveBall", "Beach Ball Curve" },
			{ "", "LightBall", "HeavyBall", "SuperLightBall", "MagnusBall", "MagnusBeachBall" } })),
		std::make_shared<GameSetting>(GameSetting({
			"Ball Size", 0,
			{ "Default", "Small", "Medium", "Large", "Gigantic"},
			{"", "SmallBall", "MediumBall", "BigBall", "GiantBall"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Ball Bounciness", 0,
			{"Default", "Low", "High", "Super High"},
			{"", "LowBounciness", "HighBounciness", "SuperBounciness"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Number Of Ball", 0,
			{"One", "Two", "Four", "Six"},
			{"", "TwoBalls", "FourBalls", "SixBalls"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Boosts Amount", 0,
			{"Default", "No Boost",  "Unlimited", "Recharge (slow)", "Recharge (fast)"},
			{"", "NoBooster", "UnlimitedBooster", "SlowRecharge",    "RapidRecharge"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Rumble", 0,
			{"None", "Default", "Slow", "Civilized", "Destruction Derby", "Spring Loaded", "Spikes Only", "Rugby", "Haunted Ball Beam", "Tactical Rumble"},
			{"", "ItemsMode", "ItemsModeSlow", "ItemsModeBallManipulators", "ItemsModeCarManipulators", "ItemsModeSprings", "ItemsModeSpikes", "ItemsModeRugby", "ItemsModeHauntedBallBeam", "ItemsModeSelection"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Boost Strength", 0,
			{"1X", "1.5X", "2X", "10X"},
			{"", "BoostMultiplier1_5x", "BoostMultiplier2x", "BoostMultiplier10x"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Gravity", 0,
			{"Default", "Low", "High", "Super High",   "Reverse"},
			{"", "LowGravity", "HighGravity", "SuperGravity", "ReverseGravity"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Demolish", 0,
			{"Default", "Disabled", "Friendly Fire", "On Contact", "On Contact (FF)"},
			{"", "NoDemolish", "DemolishAll", "AlwaysDemolishOpposing", "AlwaysDemolish"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Respawn Time", 0,
			{"3 Seconds", "2 Seconds", "1 Second", "Disable Goal Reset"},
			{"", "TwoSecondsRespawn", "OneSecondsRespawn", "DisableGoalDelay"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Bot Loadouts", 0,
			{"Default", "Random"},
			{"", "RandomizedBotLoadouts"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Audio", 0,
			{"Default", "Haunted"},
			{"", "HauntedAudio"} })),
		std::make_shared<GameSetting>(GameSetting({
			"Game Event", 0,
			{"Default", "Haunted", "Rugby"},
			{"", "HauntedGameEventRules", "RugbyGameEventRules"} }))
	};

public:

	//Textures
	std::vector<std::string> WorkshopTexturesFilesList =
	{
		"EditorLandscapeResources.upk", "EditorMaterials.upk", "EditorMeshes.upk", "EditorResources.upk", "Engine_MI_Shaders.upk", "EngineBuildings.upk", "EngineDebugMaterials.upk",
		"EngineMaterials.upk", "EngineResources.upk", "EngineVolumetrics.upk", "MapTemplateIndex.upk", "MapTemplates.upk", "mods.upk", "NodeBuddies.upk"
	};
	std::atomic<bool> IsDownloading_WorkshopTextures = false; //true from the download until the files are installed
	std::vector<std::string> CheckExist_TexturesFiles(); //cached: the menu asks every frame, the disk is checked every 2 seconds at most
	void DownloadWorkshopTextures(); //runs on m_texturesThread
	std::atomic<long long> Download_Textrures_Progress = 0;
	std::atomic<long long> m_texturesDownloadTotal = 0; //0 until the server sends the size
	std::atomic<bool> m_texturesInstalling = false; //downloaded, now extracting and copying
	std::atomic<bool> m_texturesFinished = false; //set by the thread when it ends, consumed while rendering
	std::thread m_texturesThread;
	std::string m_texturesError; //written by the thread before m_texturesFinished is set, empty when it went fine
	bool m_texturesKeptExtracted = false; //the extracted files were kept so they can be copied by hand
	PluginTexts m_texturesTexts; //copies taken when the download starts
	std::string m_texturesUrl;
	bool m_texturesUseBatchFile = false;
	std::vector<std::string> m_missingTextures;
	bool m_missingTexturesChecked = false;
	std::chrono::steady_clock::time_point m_missingTexturesCheckTime;
	std::string InstallWorkshopTextures(bool& keptExtracted);
	void StartTexturesDownload();
	void UpdateTexturesDownload();
	void renderTexturesProgressBar();
	std::filesystem::path GetTexturesExtractFolder();

public:
	//Variables
	bool DownloadTexturesBool = false;
	std::string IfNoPreviewImagePath;
	std::filesystem::path RLCookedPCConsole_Path;

public:
	//Local Maps
	std::vector<Map> MapList;
	std::vector<std::string> GetJSONLocalMapInfos(std::string jsonFilePath);
	void RefreshMapsFunct(std::string mapsfolders);
	void AddMapManually(std::string mapName, std::string mapAuthor, std::string mapDescription, std::filesystem::path mapsDirectoryPath, std::filesystem::path mapFilePath, std::filesystem::path imagePath);

public:
	//Display mode
	float maxTextSize = 160.f;
	std::shared_ptr<ImageWrapper> MapsDisplayMode_Logo1_Image;
	std::shared_ptr<ImageWrapper> MapsDisplayMode_Logo1_SelectedImage;
	std::shared_ptr<ImageWrapper> MapsDisplayMode_Logo2_Image;
	std::shared_ptr<ImageWrapper> MapsDisplayMode_Logo2_SelectedImage;

public:
	//Related to download
	void CreateJSONLocalWorkshopInfos(std::string jsonFileName, std::string workshopMapPath, std::string mapTitle, std::string mapAuthor, std::string mapDescription,
		std::string mapPreviewUrl);
	bool IsRetrievingWorkshopFiles = false;
	bool DownloadFailed = false;
	bool UserIsChoosingYESorNO = false;
	bool FolderErrorBool = false;
	bool AcceptTheDownload = false;

	//Add Map and Extract run on this thread so the game doesn't freeze; one task at a time
	std::thread m_mapTaskThread;
	std::atomic<bool> m_mapTaskRunning = false;
	std::atomic<bool> m_mapTaskFinished = false; //set by the task when it ends, consumed while rendering
	std::atomic<bool> m_unloading = false; //tells background work to stop
	std::string m_mapTaskWorkingText;
	std::string m_mapTaskError; //written by the task before m_mapTaskFinished is set, empty when it went fine
	bool m_mapTaskAddsMap = false;
	bool m_mapTaskOpenPopup = false; //the working popup is opened once, so it never fights another popup for the same spot
	void StartMapTask(const std::string& workingText, bool addsMap, std::function<std::string()> task);
	void ExtractMapInBackground(const Map& map, bool useBatchFile);
	std::string ExtractMapZip(const std::filesystem::path& zipPath, const std::filesystem::path& mapFolder, bool useBatchFile, const PluginTexts& texts);
	void renderMapTaskPopups();

	BakkesPluginsMapInstaller m_bakkesPluginsMapInstaller;

public:
	//utils
	std::string replace(std::string s, char c1, char c2);
	std::vector<std::string> FindAllSubstringInAString(std::string texte, std::string beginString, std::string endString);
	void renameFileToUPK(std::filesystem::path filePath);
	std::string UdkInDirectory(std::string dirPath);
	void LoadConfig();
	void SaveInCFG();
	bool FileIsInDirectoryRecursive(std::string dirPath, std::string filename);
	float DoRatio(float x, float y);
	void CleanHTML(std::string& S);
	void replaceAll(std::string& str, const std::string& from, const std::string& to);
	void eraseAll(std::string& str, const std::string& from);
	std::vector<std::string> GetDrives();

public:
	//ImGui SettingsWindow Functions
	void RenderSettings() override;
	std::string GetPluginName() override;

public:
	//ImGui
	bool isWindowOpen_ = false;
	bool isMinimized_ = false;
	std::string menuTitle_ = "Workshop Map Loader & Downloader v" + PluginVersion + " | Made By Vync";

	//Quick search ctrl+f
	void renderQuickSearch();
	bool isQuickSearchDisplayed = false;
	bool QuickSearch_Searching = false;
	char QuickSearch_KeyWordBuf[128];
	std::vector<Map> QuickSearch_GetMapList(std::string keyWord);

	void Render() override;
	std::string GetMenuName() override;
	std::string GetMenuTitle() override;
	void SetImGuiContext(uintptr_t ctx) override;
	bool ShouldBlockInput() override;
	bool IsActiveOverlay() override;
	void OnOpen() override;
	void OnClose() override;

	void renderUnderLine(ImColor col_);
	void renderLink(std::string link);
	void renderImageButton(ImTextureID user_texture_id, ImVec2 size, std::function<void()> function);
	void CenterNexIMGUItItem(float itemWidth);
	void AlignRightNexIMGUItItem(float itemWidth, float borderGap);
	std::string LimitTextSize(std::string str, float maxTextSize); //à mettre dans utils

	//Popups
	void renderNewUpdatePopup();
	void renderInfoPopup(const char* popupName, const char* label);
	void renderYesNoPopup(const char* popupName, const char* label, std::function<void()> yesFunc, std::function<void()> noFunc);
	void renderFolderErrorPopup();
	void renderExtractMapFilesPopup(Map curMap);
	void renderAcceptDownload();
	void renderDownloadFailedPopup();
	void renderDownloadTexturesPopup(std::vector<std::string> missingTextureFiles);

	bool AddedMapSccuessfully = false;
	void renderAddMapManuallyPopup();
	void renderHelpMarker(const char* label);

	void renderMaps();
	void renderMaps_DisplayMode_0(Map map);
	void renderMaps_DisplayMode_1(Map map, float buttonWidth);

	void renderLaunchModePopup(Map curMap);
	void renderCustomGamePopup(Map curMap);
	
	ImVec2 CalcRealTextSize(const char* text, float fontSize);
	void renderText(const char* text, float fontSize = 13.f);
};
