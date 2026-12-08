#include "pch.h"

namespace Utils
{
	std::wstring StringToWideString(const std::string& p_value)
	{
		const int length = MultiByteToWideChar(CP_ACP, 0, p_value.c_str(), static_cast<int>(p_value.length()) + 1, nullptr, 0);
		std::vector<wchar_t> buffer(length);
		MultiByteToWideChar(CP_ACP, 0, p_value.c_str(), static_cast<int>(p_value.length()) + 1, buffer.data(), length);
		return std::wstring(buffer.data());
	}

	std::string ConvertToMB(const std::string& p_value)
	{
		unsigned long long bytes = 0;
		try
		{
			bytes = std::stoull(p_value);
		}
		catch(const std::exception&)
		{
			return "0 Bytes";
		}

		const char* units[] = { "Bytes", "KB", "MB", "GB", "TB" };
		double value = static_cast<double>(bytes);
		int unitIndex = 0;
		while(value >= 1024.0 && unitIndex < 4)
		{
			value /= 1024.0;
			unitIndex++;
		}

		std::ostringstream output;
		if(unitIndex == 0)
			output << bytes;
		else
			output << std::fixed << std::setprecision(value >= 100.0 ? 0 : 1) << value;
		output << " " << units[unitIndex];
		return output.str();
	}

	bool DirectoryOrFileExists(const std::filesystem::path& p_path, std::filesystem::file_status p_status)
	{
		std::error_code error;
		if(p_status.type() == std::filesystem::file_type::none)
			p_status = std::filesystem::status(p_path, error);

		return !error && std::filesystem::exists(p_status);
	}

	int CreateUnzipBatchFile(const std::filesystem::path& p_bakkesmodPath, const std::filesystem::path& p_destinationPath,
		const std::filesystem::path& p_zipFilePath, const std::atomic<bool>* p_cancel)
	{
		//the script has a fixed name, so two extractions at once would overwrite each other's
		static std::mutex scriptMutex;
		std::lock_guard<std::mutex> lock(scriptMutex);

		std::error_code errorCode;
		std::filesystem::path destinationPath = std::filesystem::absolute(p_destinationPath, errorCode).make_preferred();
		std::filesystem::path zipFilePath = std::filesystem::absolute(p_zipFilePath, errorCode).make_preferred();
		std::filesystem::create_directories(destinationPath, errorCode);

		//The paths go straight into the script and the script is run by cscript, not by cmd, so % ^ & ! in a path stay as they are.
		//The script is UTF-16 with a byte order mark so names outside the ANSI code page survive too.
		auto vbsString = [](const std::wstring& p_value)
		{
			std::wstring result = L"\"";
			for(const wchar_t character : p_value)
			{
				result += character;
				if(character == L'"')
					result += character;
			}
			return result + L"\"";
		};
		const std::wstring script =
			L"Set objShell = CreateObject(\"Shell.Application\")\r\n"
			L"Set zip = objShell.NameSpace(" + vbsString(zipFilePath.wstring()) + L")\r\n"
			L"Set target = objShell.NameSpace(" + vbsString(destinationPath.wstring()) + L")\r\n"
			L"If zip Is Nothing Or target Is Nothing Then WScript.Quit 2\r\n"
			L"'4 = no progress dialog, 16 = yes to all, so a file that is already there never waits on a hidden prompt\r\n"
			L"target.CopyHere zip.Items, 20\r\n"
			L"WScript.Quit 0\r\n";

		const std::filesystem::path scriptPath = p_bakkesmodPath / "data" / "WorkshopMapLoader" / "temp" / "unzip.vbs";
		std::filesystem::create_directories(scriptPath.parent_path(), errorCode);
		{
			std::ofstream scriptFile(scriptPath, std::ios::binary | std::ios::trunc);
			if(!scriptFile)
				return -1;
			const wchar_t byteOrderMark = 0xFEFF;
			scriptFile.write(reinterpret_cast<const char*>(&byteOrderMark), sizeof(byteOrderMark));
			scriptFile.write(reinterpret_cast<const char*>(script.data()), static_cast<std::streamsize>(script.size() * sizeof(wchar_t)));
			if(!scriptFile)
				return -1;
		}

		const int exitCode = RunHiddenAndWait(L"cscript.exe //nologo //B \"" + scriptPath.wstring() + L"\"", 10 * 60 * 1000, p_cancel);
		std::filesystem::remove(scriptPath, errorCode);
		return exitCode;
	}

	void RenderProgressBar(float p_value, float p_maxValue, ImVec2 p_position, ImVec2 p_size, ImColor p_backgroundColor, ImColor p_progressColor,
		const char* p_label)
	{
		ImDrawList* drawList = ImGui::GetWindowDrawList();
		const float maximum = p_maxValue > 0.f ? p_maxValue : 1.f;
		const float percent = std::clamp(p_value / maximum, 0.f, 1.f);
		ImGui::BeginChild("##ProgessBar", p_size);
		drawList->AddRectFilled(p_position, ImVec2(p_position.x + p_size.x, p_position.y + p_size.y), p_backgroundColor, 15.f, 15.f);
		if(p_value > 0.f)
			drawList->AddRectFilled(p_position, ImVec2(p_position.x + percent * p_size.x, p_position.y + p_size.y), p_progressColor, 15.f, 15.f);
		const float textWidth = ImGui::CalcTextSize(p_label).x;
		drawList->AddText(ImVec2(p_position.x + (p_size.x - textWidth) * 0.5f, p_position.y + 5.f), ImColor(255, 255, 255, 255), p_label);
		ImGui::EndChild();
	}

	void RenderYesNoPopup(const char* p_popupName, const char* p_label, const char* p_yesText, const char* p_noText,
		std::function<void()> p_yesFunction, std::function<void()> p_noFunction)
	{
		if(!ImGui::BeginPopupModal(p_popupName, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
			return;

		ImGui::Text("%s", p_label);
		ImGui::NewLine();
		if(ImGui::Button(p_yesText, ImVec2(100.f, 25.f)))
			p_yesFunction();
		ImGui::SameLine();
		if(ImGui::Button(p_noText, ImVec2(100.f, 25.f)))
			p_noFunction();
		ImGui::EndPopup();
	}

	int RunHiddenAndWait(const std::wstring& p_commandLine, unsigned long p_timeoutMs, const std::atomic<bool>* p_cancel)
	{
		std::vector<wchar_t> commandLine(p_commandLine.begin(), p_commandLine.end());
		commandLine.push_back(L'\0'); //CreateProcessW may write to the command line buffer

		STARTUPINFOW startupInfo{};
		startupInfo.cb = sizeof(startupInfo);
		PROCESS_INFORMATION processInfo{};
		if(!CreateProcessW(nullptr, commandLine.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &startupInfo, &processInfo))
			return -1;
		CloseHandle(processInfo.hThread);

		const ULONGLONG startTime = GetTickCount64();
		DWORD waitResult = WAIT_TIMEOUT;
		while(waitResult == WAIT_TIMEOUT)
		{
			if((p_cancel && *p_cancel) || GetTickCount64() - startTime > p_timeoutMs)
			{
				TerminateProcess(processInfo.hProcess, 1);
				CloseHandle(processInfo.hProcess);
				return -1;
			}
			waitResult = WaitForSingleObject(processInfo.hProcess, 200);
		}

		DWORD exitCode = 1;
		if(waitResult != WAIT_OBJECT_0 || !GetExitCodeProcess(processInfo.hProcess, &exitCode))
			exitCode = static_cast<DWORD>(-1);
		CloseHandle(processInfo.hProcess);
		return static_cast<int>(exitCode);
	}

	std::wstring EscapePowerShellLiteral(const std::wstring& p_value)
	{
		//PowerShell ends a single-quoted string at ' and at the typographic quotes too; doubling one escapes it
		std::wstring result;
		for(const wchar_t character : p_value)
		{
			result += character;
			if(character == L'\'' || character == L'\x2018' || character == L'\x2019' || character == L'\x201A' || character == L'\x201B')
				result += character;
		}
		return result;
	}

	bool ExtractZip(const std::filesystem::path& p_zipPath, const std::filesystem::path& p_destination, bool p_useBatchFile,
		const std::filesystem::path& p_bakkesmodPath, std::string& p_error, const std::atomic<bool>* p_cancel)
	{
		std::error_code errorCode;
		std::filesystem::create_directories(p_destination, errorCode);

		int exitCode = 0;
		if(p_useBatchFile)
		{
			exitCode = CreateUnzipBatchFile(p_bakkesmodPath, p_destination, p_zipPath, p_cancel);
		}
		else
		{
			const std::wstring command = L"powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -Command \"Expand-Archive -LiteralPath '"
				+ EscapePowerShellLiteral(p_zipPath.wstring()) + L"' -DestinationPath '" + EscapePowerShellLiteral(p_destination.wstring())
				+ L"' -Force -ErrorAction Stop\"";
			exitCode = RunHiddenAndWait(command, 10 * 60 * 1000, p_cancel);
		}

		if(exitCode != 0)
		{
			p_error = (p_useBatchFile ? "The batch file extraction" : "PowerShell's Expand-Archive")
				+ std::string(exitCode == -1 ? " didn't start, timed out or was stopped" : " failed with exit code " + std::to_string(exitCode));
			return false;
		}
		return true;
	}

	bool HasExtension(const std::filesystem::path& p_path, std::initializer_list<const wchar_t*> p_extensions)
	{
		const std::wstring extension = p_path.extension().wstring();
		for(const wchar_t* candidate : p_extensions)
		{
			if(_wcsicmp(extension.c_str(), candidate) == 0)
				return true;
		}
		return false;
	}

	bool IsMapFileOrZip(const std::filesystem::path& p_path)
	{
		std::error_code errorCode;
		return std::filesystem::is_regular_file(p_path, errorCode) && HasExtension(p_path, { L".zip", L".udk", L".upk" });
	}
}
