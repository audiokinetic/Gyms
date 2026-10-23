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
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GymsTestReportSettingsTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter;

	FGymsTestReportSettings Parse(const TCHAR* CommandLine, const FString& DefaultPlatform = TEXT("x64_vc170"))
	{
		return FGymsTestReportSettings::Parse(CommandLine, DefaultPlatform, TEXT("D:/Saved"));
	}

	// FAutomationTestBase::TestEqual compares strings case-insensitively.
	bool TestEqualExact(FAutomationTestBase& Test, const TCHAR* What, const FString& Actual, const FString& Expected)
	{
		if (Actual.Equals(Expected, ESearchCase::CaseSensitive))
		{
			return true;
		}
		Test.AddError(FString::Printf(TEXT("%s: expected [%s] but got [%s]"), What, *Expected, *Actual));
		return false;
	}

	bool TestEqualExact(FAutomationTestBase& Test, const TCHAR* What, int32 Actual, int32 Expected)
	{
		return Test.TestEqual(What, Actual, Expected);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSettingsNothing, "GymsTestReport.Settings.NothingGivenIsInactive", GymsTestReportSettingsTests::Flags)
bool FGymsTestReportSettingsNothing::RunTest(const FString& Parameters)
{
	const FGymsTestReportSettings Settings = GymsTestReportSettingsTests::Parse(TEXT("-game -unattended"));

	TestFalse(TEXT("NothingGivenIsInactive: inactive"), Settings.IsActive());
	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("NothingGivenIsInactive: warnings"), Settings.Warnings.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSettingsServerOnly, "GymsTestReport.Settings.ServerWithoutRunIdWarns", GymsTestReportSettingsTests::Flags)
bool FGymsTestReportSettingsServerOnly::RunTest(const FString& Parameters)
{
	const FGymsTestReportSettings Settings = GymsTestReportSettingsTests::Parse(TEXT("-RoboQAServer=https://host"));

	TestFalse(TEXT("ServerWithoutRunIdWarns: inactive"), Settings.IsActive());
	if (GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("ServerWithoutRunIdWarns: warnings"), Settings.Warnings.Num(), 1))
	{
		TestTrue(TEXT("ServerWithoutRunIdWarns: warning text"), Settings.Warnings[0].Contains(TEXT("must be given together")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSettingsRunIdOnly, "GymsTestReport.Settings.RunIdWithoutServerWarns", GymsTestReportSettingsTests::Flags)
bool FGymsTestReportSettingsRunIdOnly::RunTest(const FString& Parameters)
{
	const FGymsTestReportSettings Settings = GymsTestReportSettingsTests::Parse(TEXT("-RoboQARunId=42"));

	TestFalse(TEXT("RunIdWithoutServerWarns: inactive"), Settings.IsActive());
	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("RunIdWithoutServerWarns: warnings"), Settings.Warnings.Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSettingsEmptyServer, "GymsTestReport.Settings.EmptyServerValueCountsAsAbsent", GymsTestReportSettingsTests::Flags)
bool FGymsTestReportSettingsEmptyServer::RunTest(const FString& Parameters)
{
	const FGymsTestReportSettings Settings = GymsTestReportSettingsTests::Parse(TEXT("-RoboQAServer= -RoboQARunId=42"));

	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("EmptyServerValueCountsAsAbsent: URL"), Settings.ServerURL, FString());
	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("EmptyServerValueCountsAsAbsent: warnings"), Settings.Warnings.Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSettingsServerAndRunId, "GymsTestReport.Settings.ServerAndRunIdBuildURLAndDefaultPath", GymsTestReportSettingsTests::Flags)
bool FGymsTestReportSettingsServerAndRunId::RunTest(const FString& Parameters)
{
	const FGymsTestReportSettings Settings = GymsTestReportSettingsTests::Parse(TEXT("-RoboQAServer=https://host/ -RoboQARunId=42"));

	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("ServerAndRunIdBuildURLAndDefaultPath: URL"), Settings.ServerURL, FString(TEXT("https://host/api/runs/42/import-junit")));
	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("ServerAndRunIdBuildURLAndDefaultPath: report path"), Settings.ReportPath, FString(TEXT("D:/Saved/RoboQA/TestReport.xml")));
	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("ServerAndRunIdBuildURLAndDefaultPath: platform"), Settings.Platform, FString(TEXT("x64_vc170")));
	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("ServerAndRunIdBuildURLAndDefaultPath: warnings"), Settings.Warnings.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSettingsPlatformFlag, "GymsTestReport.Settings.PlatformFlagOverridesDefault", GymsTestReportSettingsTests::Flags)
bool FGymsTestReportSettingsPlatformFlag::RunTest(const FString& Parameters)
{
	const FGymsTestReportSettings Settings = GymsTestReportSettingsTests::Parse(TEXT("-RoboQAServer=https://host -RoboQARunId=42 -RoboQAPlatform=PS5"));

	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("PlatformFlagOverridesDefault: platform"), Settings.Platform, FString(TEXT("PS5")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSettingsConsoleFlag, "GymsTestReport.Settings.PlatformFlagSendsWithoutDefault", GymsTestReportSettingsTests::Flags)
bool FGymsTestReportSettingsConsoleFlag::RunTest(const FString& Parameters)
{
	const FGymsTestReportSettings Settings = GymsTestReportSettingsTests::Parse(TEXT("-RoboQAServer=https://host -RoboQARunId=42 -RoboQAPlatform=PS5"), FString());

	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("PlatformFlagSendsWithoutDefault: URL"), Settings.ServerURL, FString(TEXT("https://host/api/runs/42/import-junit")));
	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("PlatformFlagSendsWithoutDefault: platform"), Settings.Platform, FString(TEXT("PS5")));
	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("PlatformFlagSendsWithoutDefault: warnings"), Settings.Warnings.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSettingsNoPlatform, "GymsTestReport.Settings.NoPlatformSavesButDoesNotSend", GymsTestReportSettingsTests::Flags)
bool FGymsTestReportSettingsNoPlatform::RunTest(const FString& Parameters)
{
	const FGymsTestReportSettings Settings = GymsTestReportSettingsTests::Parse(TEXT("-RoboQAServer=https://host -RoboQARunId=42"), FString());

	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("NoPlatformSavesButDoesNotSend: URL"), Settings.ServerURL, FString());
	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("NoPlatformSavesButDoesNotSend: report path"), Settings.ReportPath, FString(TEXT("D:/Saved/RoboQA/TestReport.xml")));
	if (GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("NoPlatformSavesButDoesNotSend: warnings"), Settings.Warnings.Num(), 1))
	{
		TestTrue(TEXT("NoPlatformSavesButDoesNotSend: warning names the path"), Settings.Warnings[0].Contains(TEXT("D:/Saved/RoboQA/TestReport.xml")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSettingsExplicitPath, "GymsTestReport.Settings.ExplicitReportPathWins", GymsTestReportSettingsTests::Flags)
bool FGymsTestReportSettingsExplicitPath::RunTest(const FString& Parameters)
{
	const FGymsTestReportSettings Settings = GymsTestReportSettingsTests::Parse(TEXT("-RoboQAServer=https://host -RoboQARunId=42 -RoboQAReportPath=D:/Out/Report.xml"));

	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("ExplicitReportPathWins: report path"), Settings.ReportPath, FString(TEXT("D:/Out/Report.xml")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSettingsEmptyPath, "GymsTestReport.Settings.EmptyReportPathFallsBackToDefault", GymsTestReportSettingsTests::Flags)
bool FGymsTestReportSettingsEmptyPath::RunTest(const FString& Parameters)
{
	const FGymsTestReportSettings AtEnd = GymsTestReportSettingsTests::Parse(TEXT("-RoboQAServer=https://host -RoboQARunId=42 -RoboQAReportPath="));
	const FGymsTestReportSettings BeforeAnotherSwitch = GymsTestReportSettingsTests::Parse(TEXT("-RoboQAReportPath= -RoboQAServer=https://host -RoboQARunId=42"));

	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("EmptyReportPathFallsBackToDefault: at the end"), AtEnd.ReportPath, FString(TEXT("D:/Saved/RoboQA/TestReport.xml")));
	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("EmptyReportPathFallsBackToDefault: before another switch"), BeforeAnotherSwitch.ReportPath, FString(TEXT("D:/Saved/RoboQA/TestReport.xml")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSettingsPathOnly, "GymsTestReport.Settings.ReportPathAloneSavesWithoutSending", GymsTestReportSettingsTests::Flags)
bool FGymsTestReportSettingsPathOnly::RunTest(const FString& Parameters)
{
	const FGymsTestReportSettings Settings = GymsTestReportSettingsTests::Parse(TEXT("-RoboQAReportPath=D:/Out/Report.xml"));

	TestTrue(TEXT("ReportPathAloneSavesWithoutSending: active"), Settings.IsActive());
	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("ReportPathAloneSavesWithoutSending: URL"), Settings.ServerURL, FString());
	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("ReportPathAloneSavesWithoutSending: report path"), Settings.ReportPath, FString(TEXT("D:/Out/Report.xml")));
	GymsTestReportSettingsTests::TestEqualExact(*this, TEXT("ReportPathAloneSavesWithoutSending: warnings"), Settings.Warnings.Num(), 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
