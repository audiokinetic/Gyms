/*******************************************************************************
The content of this file includes portions of the AUDIOKINETIC Wwise Technology
released in source code form as part of the SDK installer package.

Commercial License Usage

Licensees holding valid commercial licenses to the AUDIOKINETIC Wwise Technology
may use this file in accordance with the end user license agreement provided
with the software or, alternatively, in accordance with the terms contained in a
written agreement between you and Audiokinetic Inc.

Apache License Usage

Alternatively, this file may be used under the Apache License, Version 2.0 (the
"Apache License"); you may not use this file except in compliance with the
Apache License. You may obtain a copy of the Apache License at
http://www.apache.org/licenses/LICENSE-2.0.

Unless required by applicable law or agreed to in writing, software distributed
under the Apache License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES
OR CONDITIONS OF ANY KIND, either express or implied. See the Apache License for
the specific language governing permissions and limitations under the License.
*******************************************************************************/

#include "GymsTestReportSettings.h"

#include "Misc/EngineVersionComparison.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace GymsTestReportSettingsParsing
{
	const TCHAR* const ImportJUnitURLFormat = TEXT("{0}/api/runs/{1}/import-junit");
	const TCHAR* const DefaultReportFileName = TEXT("RoboQA/TestReport.xml");

	FString ParseValue(const TCHAR* CommandLine, const TCHAR* Switch)
	{
		FString Value;
		FParse::Value(CommandLine, Switch, Value);
		// FParse::Value skips the whitespace after "=", so an empty value reads the next switch as its value.
		if (Value.StartsWith(TEXT("-")))
		{
			Value.Empty();
		}
		return Value;
	}
}

FGymsTestReportSettings FGymsTestReportSettings::Parse(const TCHAR* CommandLine, const FString& DefaultPlatform, const FString& SavedDir)
{
	using namespace GymsTestReportSettingsParsing;

	FGymsTestReportSettings Settings;

	FString ServerAddress = ParseValue(CommandLine, TEXT("-RoboQAServer="));
	const FString RunId = ParseValue(CommandLine, TEXT("-RoboQARunId="));
	if (!ServerAddress.IsEmpty() && !RunId.IsEmpty())
	{
		ServerAddress.RemoveFromEnd(TEXT("/"));
		Settings.ServerURL = FString::Format(ImportJUnitURLFormat, {ServerAddress, RunId});
	}
	else if (!ServerAddress.IsEmpty() || !RunId.IsEmpty())
	{
		Settings.Warnings.Add(TEXT("-RoboQAServer and -RoboQARunId must be given together. Test results will not be sent to RoboQA Central."));
	}

	Settings.ReportPath = ParseValue(CommandLine, TEXT("-RoboQAReportPath="));
	if (Settings.ReportPath.IsEmpty() && !Settings.ServerURL.IsEmpty())
	{
		Settings.ReportPath = FPaths::Combine(SavedDir, DefaultReportFileName);
	}

	if (!Settings.ServerURL.IsEmpty())
	{
		Settings.Platform = ParseValue(CommandLine, TEXT("-RoboQAPlatform="));
		if (Settings.Platform.IsEmpty())
		{
			Settings.Platform = DefaultPlatform;
		}
		if (Settings.Platform.IsEmpty())
		{
			Settings.Warnings.Add(FString::Printf(TEXT("-RoboQAPlatform is required on this platform. Test results will be saved to %s but not sent to RoboQA Central."), *Settings.ReportPath));
			Settings.ServerURL.Empty();
		}
	}

	return Settings;
}

FString FGymsTestReportSettings::GetDefaultPlatform()
{
#if PLATFORM_WINDOWS
#if UE_VERSION_OLDER_THAN(5, 8, 0)
	return TEXT("x64_vc170");
#else
	return TEXT("x64_vc180");
#endif
#elif PLATFORM_MAC
	return TEXT("Mac");
#elif PLATFORM_TVOS
	return TEXT("tvOS");
#elif PLATFORM_IOS
	return TEXT("iOS");
#elif PLATFORM_ANDROID
	return TEXT("Android");
#else
	return FString();
#endif
}

FString FGymsTestReportSettings::GetBuildConfig()
{
	return TEXT(GYMS_ROBOQA_BUILD_CONFIG);
}
