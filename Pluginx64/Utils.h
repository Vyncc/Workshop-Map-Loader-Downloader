#pragma once

namespace Utils
{
	std::wstring StringToWideString(const std::string& p_value);
	std::string ConvertToMB(const std::string& p_value);
	bool DirectoryOrFileExists(const std::filesystem::path& p_path, std::filesystem::file_status p_status = std::filesystem::file_status{});
	//The "Batch File" unzip method: extracts with the Windows shell (Shell.Application CopyHere) from a cscript run without a console window.
	//Returns cscript's exit code, or -1 if the script couldn't be written or cscript didn't start, timed out or was cancelled
	int CreateUnzipBatchFile(const std::filesystem::path& p_bakkesmodPath, const std::filesystem::path& p_destinationPath,
		const std::filesystem::path& p_zipFilePath, const std::atomic<bool>* p_cancel = nullptr);
	void RenderProgressBar(float p_value, float p_maxValue, ImVec2 p_position, ImVec2 p_size, ImColor p_backgroundColor, ImColor p_progressColor,
		const char* p_label);
	void RenderYesNoPopup(const char* p_popupName, const char* p_label, const char* p_yesText, const char* p_noText,
		std::function<void()> p_yesFunction, std::function<void()> p_noFunction);

	//Runs a command line without a console window and waits for it. Returns its exit code, or -1 if it couldn't start,
	//timed out or was cancelled (the process is then terminated)
	int RunHiddenAndWait(const std::wstring& p_commandLine, unsigned long p_timeoutMs, const std::atomic<bool>* p_cancel = nullptr);
	std::wstring EscapePowerShellLiteral(const std::wstring& p_value);
	//Extracts a zip with PowerShell's Expand-Archive or with the unzip batch file, without a console window. It waits for the extraction,
	//so call it off the render thread. Returns false and fills p_error when the extractor reports a failure
	bool ExtractZip(const std::filesystem::path& p_zipPath, const std::filesystem::path& p_destination, bool p_useBatchFile,
		const std::filesystem::path& p_bakkesmodPath, std::string& p_error, const std::atomic<bool>* p_cancel = nullptr);
	bool HasExtension(const std::filesystem::path& p_path, std::initializer_list<const wchar_t*> p_extensions); //case-insensitive, like L".zip"
	bool IsMapFileOrZip(const std::filesystem::path& p_path); //an existing regular file ending in .zip, .udk or .upk
}
