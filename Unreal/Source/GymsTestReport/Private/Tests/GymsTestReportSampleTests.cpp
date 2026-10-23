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

// Usage: -GymsTestReportSamples -ExecCmds="Automation RunTests GymsTestReportSample; Quit"

#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GymsTestReportSampleTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter;

	// Some samples fail on purpose: without the switch they pass with no output, so filter-wide runs stay green.
	bool IsEnabled()
	{
		return FParse::Param(FCommandLine::Get(), TEXT("GymsTestReportSamples"));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSampleAllPassInfoOnly, "GymsTestReportSampleAllPass.InfoOnly", GymsTestReportSampleTests::Flags)
bool FGymsTestReportSampleAllPassInfoOnly::RunTest(const FString& Parameters)
{
	if (!GymsTestReportSampleTests::IsEnabled())
	{
		return true;
	}
	AddInfo(TEXT("Loading the sample map"));
	AddInfo(TEXT("Sample map loaded"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSampleAllPassInfoAndWarning, "GymsTestReportSampleAllPass.InfoAndWarning", GymsTestReportSampleTests::Flags)
bool FGymsTestReportSampleAllPassInfoAndWarning::RunTest(const FString& Parameters)
{
	if (!GymsTestReportSampleTests::IsEnabled())
	{
		return true;
	}
	AddInfo(TEXT("Posting the sample event"));
	AddWarning(TEXT("Sample event took longer than expected to start"));
	AddInfo(TEXT("Sample event finished"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSampleAllPassMultipleWarnings, "GymsTestReportSampleAllPass.MultipleWarnings", GymsTestReportSampleTests::Flags)
bool FGymsTestReportSampleAllPassMultipleWarnings::RunTest(const FString& Parameters)
{
	if (!GymsTestReportSampleTests::IsEnabled())
	{
		return true;
	}
	AddInfo(TEXT("Registering the sample game objects"));
	AddWarning(TEXT("Sample game object 1 has no listener"));
	AddWarning(TEXT("Sample game object 2 has no listener"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSampleAllFailSingleError, "GymsTestReportSampleAllFail.SingleError", GymsTestReportSampleTests::Flags)
bool FGymsTestReportSampleAllFailSingleError::RunTest(const FString& Parameters)
{
	if (!GymsTestReportSampleTests::IsEnabled())
	{
		return true;
	}
	AddInfo(TEXT("Loading the sample bank"));
	AddError(TEXT("Sample bank failed to load"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSampleAllFailWarningsAndErrors, "GymsTestReportSampleAllFail.WarningsAndErrors", GymsTestReportSampleTests::Flags)
bool FGymsTestReportSampleAllFailWarningsAndErrors::RunTest(const FString& Parameters)
{
	if (!GymsTestReportSampleTests::IsEnabled())
	{
		return true;
	}
	AddInfo(TEXT("Starting the sample room"));
	AddWarning(TEXT("Sample room has no reverb"));
	AddError(TEXT("Sample portal is not connected"));
	AddInfo(TEXT("Retrying with the second portal"));
	AddError(TEXT("Second sample portal is not connected"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSampleAllFailSpecialCharacters, "GymsTestReportSampleAllFail.SpecialCharacters", GymsTestReportSampleTests::Flags)
bool FGymsTestReportSampleAllFailSpecialCharacters::RunTest(const FString& Parameters)
{
	if (!GymsTestReportSampleTests::IsEnabled())
	{
		return true;
	}
	AddInfo(TEXT("Comparing <Expected> & \"Actual\" values"));
	AddWarning(TEXT("Tolerance is 'loose'"));
	AddError(TEXT("Expected <1> & got 'two'"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSampleAllFailMultilineMessage, "GymsTestReportSampleAllFail.MultilineMessage", GymsTestReportSampleTests::Flags)
bool FGymsTestReportSampleAllFailMultilineMessage::RunTest(const FString& Parameters)
{
	if (!GymsTestReportSampleTests::IsEnabled())
	{
		return true;
	}
	AddInfo(TEXT("Sample output:\nline one\nline two"));
	FString WarningWithNonAsciiCharacter = TEXT("Sample column\tvalue caf");
	WarningWithNonAsciiCharacter.AppendChar(TCHAR(0x00E9));
	AddWarning(WarningWithNonAsciiCharacter);
	AddError(TEXT("First line of the sample error\nSecond line of the sample error"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSampleAllFailReturnsFalseWithoutError, "GymsTestReportSampleAllFail.ReturnsFalseWithoutError", GymsTestReportSampleTests::Flags)
bool FGymsTestReportSampleAllFailReturnsFalseWithoutError::RunTest(const FString& Parameters)
{
	if (!GymsTestReportSampleTests::IsEnabled())
	{
		return true;
	}
	AddInfo(TEXT("Checking the sample result"));
	AddWarning(TEXT("Sample result is empty"));
	return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSampleMixedPassInfo, "GymsTestReportSampleMixed.PassInfo", GymsTestReportSampleTests::Flags)
bool FGymsTestReportSampleMixedPassInfo::RunTest(const FString& Parameters)
{
	if (!GymsTestReportSampleTests::IsEnabled())
	{
		return true;
	}
	AddInfo(TEXT("Sample switch set"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSampleMixedPassWithWarning, "GymsTestReportSampleMixed.PassWithWarning", GymsTestReportSampleTests::Flags)
bool FGymsTestReportSampleMixedPassWithWarning::RunTest(const FString& Parameters)
{
	if (!GymsTestReportSampleTests::IsEnabled())
	{
		return true;
	}
	AddInfo(TEXT("Sample state set"));
	AddWarning(TEXT("Sample state group is deprecated"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSampleMixedFailWithWarning, "GymsTestReportSampleMixed.FailWithWarning", GymsTestReportSampleTests::Flags)
bool FGymsTestReportSampleMixedFailWithWarning::RunTest(const FString& Parameters)
{
	if (!GymsTestReportSampleTests::IsEnabled())
	{
		return true;
	}
	AddInfo(TEXT("Seeking the sample source"));
	AddWarning(TEXT("Sample source is streamed"));
	AddError(TEXT("Seek position is past the end of the sample source"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportSampleMixedFailMultipleErrors, "GymsTestReportSampleMixed.FailMultipleErrors", GymsTestReportSampleTests::Flags)
bool FGymsTestReportSampleMixedFailMultipleErrors::RunTest(const FString& Parameters)
{
	if (!GymsTestReportSampleTests::IsEnabled())
	{
		return true;
	}
	AddError(TEXT("Sample event 1 is still playing"));
	AddInfo(TEXT("Stopping the sample events again"));
	AddError(TEXT("Sample event 2 is still playing"));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
