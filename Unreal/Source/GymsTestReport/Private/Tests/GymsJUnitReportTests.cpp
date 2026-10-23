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

#include "GymsJUnitReport.h"
#include "AutomationState.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GymsJUnitReportTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter;

	FDateTime At(int32 Second, int32 Millisecond = 0)
	{
		return FDateTime(2026, 10, 22, 12, 0, Second, Millisecond);
	}

	FDateTime FallbackTimestamp()
	{
		return FDateTime(2026, 1, 2, 3, 4, 5, 6);
	}

	FAutomationExecutionEntry MakeEntry(EAutomationEventType Type, const FString& Message, const FDateTime& Timestamp, const FString& Filename = FString(), int32 LineNumber = 0)
	{
		FAutomationExecutionEntry Entry(FAutomationEvent(Type, Message), Filename, LineNumber);
		Entry.Timestamp = Timestamp;
		return Entry;
	}

	FGymsTestCaseResult MakeResult(const FString& FullPath, EGymsTestOutcome Outcome, double Duration, const TArray<FAutomationExecutionEntry>& Entries)
	{
		FGymsTestCaseResult Result;
		Result.FullPath = FullPath;
		int32 LastDotIndex;
		Result.DisplayName = FullPath.FindLastChar(TEXT('.'), LastDotIndex) ? FullPath.Mid(LastDotIndex + 1) : FullPath;
		Result.Outcome = Outcome;
		Result.Duration = Duration;
		Result.Entries = Entries;
		return Result;
	}

	// On desktop platforms, also saves the report as Saved/Automation/GymsTestReport/<CaseName>.xml.
	FString Format(const TCHAR* CaseName, const TArray<FGymsTestCaseResult>& Results)
	{
		const FString Report = GymsJUnitReport::Format(Results, TEXT("HOST"), FallbackTimestamp());
#if PLATFORM_DESKTOP
		if (!Report.IsEmpty())
		{
			FFileHelper::SaveStringToFile(Report, *FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation/GymsTestReport"), FString(CaseName) + TEXT(".xml")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		}
#endif
		return Report;
	}

	FString JoinLines(const TArray<FString>& Lines)
	{
		FString Joined;
		for (const FString& Line : Lines)
		{
			Joined += Line + LINE_TERMINATOR;
		}
		return Joined;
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

	int32 CountOccurrences(const FString& Text, const FString& Pattern)
	{
		int32 Count = 0;
		int32 FoundIndex = Text.Find(Pattern, ESearchCase::CaseSensitive);
		while (FoundIndex != INDEX_NONE)
		{
			++Count;
			FoundIndex = Text.Find(Pattern, ESearchCase::CaseSensitive, ESearchDir::FromStart, FoundIndex + Pattern.Len());
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportPassedTest, "GymsTestReport.JUnit.PassedTestHasNoChildAndLogsItsEntries", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportPassedTest::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	const FString Report = Format(TEXT("PassedTest"), {MakeResult(TEXT("Foo.Bar"), EGymsTestOutcome::Passed, 1.5, {
		MakeEntry(EAutomationEventType::Info, TEXT("Loading"), At(0)),
		MakeEntry(EAutomationEventType::Warning, TEXT("Slow start"), At(1, 250))
	})});

	const FString Expected = JoinLines({
		TEXT("<?xml version=\"1.0\" encoding=\"UTF-8\"?>"),
		TEXT("<testsuites>"),
		TEXT("\t<testsuite name=\"Foo\" timestamp=\"2026-10-22T12:00:00.000Z\" tests=\"1\" failures=\"0\" errors=\"0\" skipped=\"0\" time=\"1.500\" hostname=\"HOST\">"),
		TEXT("\t\t<testcase name=\"Bar\" classname=\"Foo.Bar\" time=\"1.500\" status=\"run\" />"),
		TEXT("\t\t<log>"),
		TEXT("\t\t\t<msg sev=\"0\" time=\"0.000\">[Bar] Loading</msg>"),
		TEXT("\t\t\t<msg sev=\"1\" time=\"1.250\">[Bar] Slow start</msg>"),
		TEXT("\t\t</log>"),
		TEXT("\t</testsuite>"),
		TEXT("</testsuites>")
	});
	GymsJUnitReportTests::TestEqualExact(*this, TEXT("PassedTestHasNoChildAndLogsItsEntries: whole report"), Report, Expected);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportFailedTest, "GymsTestReport.JUnit.FailedTestHasOneFailureWithItsWholeLog", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportFailedTest::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	const FString Report = Format(TEXT("FailedTest"), {MakeResult(TEXT("Foo.Bar"), EGymsTestOutcome::Failed, 3.0, {
		MakeEntry(EAutomationEventType::Info, TEXT("Loading"), At(0)),
		MakeEntry(EAutomationEventType::Warning, TEXT("Slow"), At(1, 250)),
		MakeEntry(EAutomationEventType::Error, TEXT("First error"), At(2), TEXT("D:/Build/Source/Foo.cpp"), 12),
		MakeEntry(EAutomationEventType::Error, TEXT("Second error"), At(3))
	})});

	const FString ExpectedTestCase = JoinLines({
		TEXT("\t\t<testcase name=\"Bar\" classname=\"Foo.Bar\" time=\"3.000\" status=\"run\">"),
		TEXT("\t\t\t<failure message=\"First error\">\n[12:00:00.000] Info: Loading\n[12:00:01.250] Warning: Slow\n[12:00:02.000] Error: First error (Foo.cpp:12)\n[12:00:03.000] Error: Second error\n</failure>"),
		TEXT("\t\t</testcase>")
	});
	TestTrue(TEXT("FailedTestHasOneFailureWithItsWholeLog: test case with the whole log"), Report.Contains(ExpectedTestCase, ESearchCase::CaseSensitive));
	GymsJUnitReportTests::TestEqualExact(*this, TEXT("FailedTestHasOneFailureWithItsWholeLog: failure count"), CountOccurrences(Report, TEXT("<failure ")), 1);
	TestTrue(TEXT("FailedTestHasOneFailureWithItsWholeLog: suite failures"), Report.Contains(TEXT("tests=\"1\" failures=\"1\" errors=\"0\" skipped=\"0\""), ESearchCase::CaseSensitive));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportFailedWithoutError, "GymsTestReport.JUnit.FailedTestWithoutErrorUsesFixedMessage", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportFailedWithoutError::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	const FString Report = Format(TEXT("FailedWithoutError"), {MakeResult(TEXT("Foo.Bar"), EGymsTestOutcome::Failed, 1.0, {
		MakeEntry(EAutomationEventType::Info, TEXT("Checking"), At(0))
	})});

	TestTrue(TEXT("FailedTestWithoutErrorUsesFixedMessage: failure"), Report.Contains(TEXT("<failure message=\"Test failed without an error message\">\n[12:00:00.000] Info: Checking\n</failure>"), ESearchCase::CaseSensitive));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportSkippedTest, "GymsTestReport.JUnit.SkippedTestHasSkippedChild", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportSkippedTest::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	const FString Report = Format(TEXT("SkippedTest"), {MakeResult(TEXT("Foo.Bar"), EGymsTestOutcome::Skipped, 0.0, {})});

	const FString ExpectedTestCase = JoinLines({
		TEXT("\t\t<testcase name=\"Bar\" classname=\"Foo.Bar\" time=\"0.000\" status=\"skip\">"),
		TEXT("\t\t\t<skipped />"),
		TEXT("\t\t</testcase>")
	});
	TestTrue(TEXT("SkippedTestHasSkippedChild: test case"), Report.Contains(ExpectedTestCase, ESearchCase::CaseSensitive));
	TestTrue(TEXT("SkippedTestHasSkippedChild: suite counts"), Report.Contains(TEXT("tests=\"1\" failures=\"0\" errors=\"0\" skipped=\"1\""), ESearchCase::CaseSensitive));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportUnfinishedTest, "GymsTestReport.JUnit.UnfinishedTestIsReportedAsFailure", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportUnfinishedTest::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	FGymsTestCaseResult Result = MakeResult(TEXT("Foo.Bar"), EGymsTestOutcome::Unfinished, 1.0, {
		MakeEntry(EAutomationEventType::Info, TEXT("Started"), At(0))
	});
	Result.UnfinishedStateName = TEXT("InProcess");
	const FString Report = Format(TEXT("UnfinishedTest"), {Result});

	TestTrue(TEXT("UnfinishedTestIsReportedAsFailure: failure"), Report.Contains(TEXT("<failure message=\"Test ended in state InProcess\">\n[12:00:00.000] Info: Started\n</failure>"), ESearchCase::CaseSensitive));
	TestTrue(TEXT("UnfinishedTestIsReportedAsFailure: suite failures"), Report.Contains(TEXT("tests=\"1\" failures=\"1\""), ESearchCase::CaseSensitive));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportSuiteLog, "GymsTestReport.JUnit.SuiteLogHoldsEveryEntryOfEveryTestAfterTheTestCases", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportSuiteLog::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	const FString Report = Format(TEXT("SuiteLog"), {
		MakeResult(TEXT("Foo.A"), EGymsTestOutcome::Passed, 1.0, {
			MakeEntry(EAutomationEventType::Info, TEXT("a1"), At(0)),
			MakeEntry(EAutomationEventType::Info, TEXT("a2"), At(2))
		}),
		MakeResult(TEXT("Foo.B"), EGymsTestOutcome::Failed, 1.0, {
			MakeEntry(EAutomationEventType::Error, TEXT("b1"), At(1))
		})
	});

	const FString ExpectedLog = JoinLines({
		TEXT("\t\t</testcase>"),
		TEXT("\t\t<log>"),
		TEXT("\t\t\t<msg sev=\"0\" time=\"0.000\">[A] a1</msg>"),
		TEXT("\t\t\t<msg sev=\"0\" time=\"2.000\">[A] a2</msg>"),
		TEXT("\t\t\t<msg sev=\"2\" time=\"1.000\">[B] b1</msg>"),
		TEXT("\t\t</log>"),
		TEXT("\t</testsuite>")
	});
	TestTrue(TEXT("SuiteLogHoldsEveryEntryOfEveryTestAfterTheTestCases: log after the last test case, in test then entry order"), Report.Contains(ExpectedLog, ESearchCase::CaseSensitive));
	TestFalse(TEXT("SuiteLogHoldsEveryEntryOfEveryTestAfterTheTestCases: passed test has no child"), Report.Contains(TEXT("<testcase name=\"A\" classname=\"Foo.A\" time=\"1.000\" status=\"run\">"), ESearchCase::CaseSensitive));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportNoEntries, "GymsTestReport.JUnit.SuiteWithoutEntriesHasNoLogAndUsesFallbackTimestamp", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportNoEntries::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	const FString Report = Format(TEXT("NoEntries"), {MakeResult(TEXT("Foo.Bar"), EGymsTestOutcome::Passed, 1.0, {})});

	TestFalse(TEXT("SuiteWithoutEntriesHasNoLogAndUsesFallbackTimestamp: no log"), Report.Contains(TEXT("<log>"), ESearchCase::CaseSensitive));
	TestTrue(TEXT("SuiteWithoutEntriesHasNoLogAndUsesFallbackTimestamp: timestamp"), Report.Contains(TEXT("timestamp=\"2026-01-02T03:04:05.006Z\""), ESearchCase::CaseSensitive));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportUntimedEntry, "GymsTestReport.JUnit.EntryWithoutTimestampDoesNotMoveSuiteStart", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportUntimedEntry::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	const FString Report = Format(TEXT("UntimedEntry"), {MakeResult(TEXT("Foo.Bar"), EGymsTestOutcome::Passed, 1.0, {
		MakeEntry(EAutomationEventType::Info, TEXT("untimed"), FDateTime()),
		MakeEntry(EAutomationEventType::Info, TEXT("first"), At(5)),
		MakeEntry(EAutomationEventType::Warning, TEXT("second"), At(7))
	})});

	TestTrue(TEXT("EntryWithoutTimestampDoesNotMoveSuiteStart: timestamp"), Report.Contains(TEXT("timestamp=\"2026-10-22T12:00:05.000Z\""), ESearchCase::CaseSensitive));
	TestTrue(TEXT("EntryWithoutTimestampDoesNotMoveSuiteStart: untimed entry at 0"), Report.Contains(TEXT("<msg sev=\"0\" time=\"0.000\">[Bar] untimed</msg>"), ESearchCase::CaseSensitive));
	TestTrue(TEXT("EntryWithoutTimestampDoesNotMoveSuiteStart: later entry offset"), Report.Contains(TEXT("<msg sev=\"1\" time=\"2.000\">[Bar] second</msg>"), ESearchCase::CaseSensitive));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportMarkupEscaping, "GymsTestReport.JUnit.MarkupCharactersAreEscaped", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportMarkupEscaping::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	const FString Report = Format(TEXT("MarkupEscaping"), {MakeResult(TEXT("Foo.Bar"), EGymsTestOutcome::Failed, 1.0, {
		MakeEntry(EAutomationEventType::Error, TEXT("Expected <1> & got 'two' \"x\""), At(0))
	})});

	const FString Escaped = TEXT("Expected &lt;1&gt; &amp; got &apos;two&apos; &quot;x&quot;");
	TestTrue(TEXT("MarkupCharactersAreEscaped: failure message"), Report.Contains(TEXT("<failure message=\"") + Escaped + TEXT("\">"), ESearchCase::CaseSensitive));
	TestTrue(TEXT("MarkupCharactersAreEscaped: failure content"), Report.Contains(TEXT("Error: ") + Escaped + TEXT("\n</failure>"), ESearchCase::CaseSensitive));
	TestTrue(TEXT("MarkupCharactersAreEscaped: log message"), Report.Contains(TEXT("[Bar] ") + Escaped + TEXT("</msg>"), ESearchCase::CaseSensitive));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportIllegalCharacters, "GymsTestReport.JUnit.IllegalXmlCharactersAreDropped", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportIllegalCharacters::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	FString Message = TEXT("A");
	Message.AppendChar(TCHAR(0x01));
	Message += TEXT("B\tC");
	Message.AppendChar(TCHAR(0x0B));
	Message += TEXT("D");
	Message.AppendChar(TCHAR(0xD800));
	Message += TEXT("E");
	Message.AppendChar(TCHAR(0xDC00));
	Message += TEXT("F");

	const FString Report = Format(TEXT("IllegalCharacters"), {MakeResult(TEXT("Foo.Bar"), EGymsTestOutcome::Passed, 1.0, {
		MakeEntry(EAutomationEventType::Info, Message, At(0))
	})});

	TestTrue(TEXT("IllegalXmlCharactersAreDropped: log message"), Report.Contains(TEXT("[Bar] AB\tCDEF</msg>"), ESearchCase::CaseSensitive));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportSurrogatePairs, "GymsTestReport.JUnit.SurrogatePairsAreKeptLoneSurrogatesDropped", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportSurrogatePairs::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	const TCHAR HighSurrogate = TCHAR(0xD83D);
	const TCHAR LowSurrogate = TCHAR(0xDE00);

	FString Message = TEXT("A");
	Message.AppendChar(HighSurrogate);
	Message.AppendChar(LowSurrogate);
	Message += TEXT("B");
	Message.AppendChar(HighSurrogate);

	FString ExpectedText = TEXT("[Bar] A");
	ExpectedText.AppendChar(HighSurrogate);
	ExpectedText.AppendChar(LowSurrogate);
	ExpectedText += TEXT("B</msg>");

	const FString Report = Format(TEXT("SurrogatePairs"), {MakeResult(TEXT("Foo.Bar"), EGymsTestOutcome::Passed, 1.0, {
		MakeEntry(EAutomationEventType::Info, Message, At(0))
	})});

	TestTrue(TEXT("SurrogatePairsAreKeptLoneSurrogatesDropped: pair kept, trailing lone high surrogate dropped"), Report.Contains(ExpectedText, ESearchCase::CaseSensitive));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportTypesOutcome, "GymsTestReport.Types.OutcomeFromAutomationState", GymsJUnitReportTests::Flags)
bool FGymsTestReportTypesOutcome::RunTest(const FString& Parameters)
{
	using namespace GymsTestResults;

	TestTrue(TEXT("OutcomeFromAutomationState: Success"), GetTestOutcome(EAutomationState::Success) == EGymsTestOutcome::Passed);
	TestTrue(TEXT("OutcomeFromAutomationState: Fail"), GetTestOutcome(EAutomationState::Fail) == EGymsTestOutcome::Failed);
	TestTrue(TEXT("OutcomeFromAutomationState: Skipped"), GetTestOutcome(EAutomationState::Skipped) == EGymsTestOutcome::Skipped);
	TestTrue(TEXT("OutcomeFromAutomationState: NotRun"), GetTestOutcome(EAutomationState::NotRun) == EGymsTestOutcome::Skipped);
	TestTrue(TEXT("OutcomeFromAutomationState: InProcess"), GetTestOutcome(EAutomationState::InProcess) == EGymsTestOutcome::Unfinished);
	GymsJUnitReportTests::TestEqualExact(*this, TEXT("OutcomeFromAutomationState: InProcess name"), GetAutomationStateName(EAutomationState::InProcess), FString(TEXT("InProcess")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsTestReportTypesSummary, "GymsTestReport.Types.SummaryCountsEveryOutcome", GymsJUnitReportTests::Flags)
bool FGymsTestReportTypesSummary::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	FGymsTestRunSummary Summary;
	Summary.Add(MakeResult(TEXT("Foo.Pass"), EGymsTestOutcome::Passed, 1.0, {}));
	Summary.Add(MakeResult(TEXT("Foo.Fail"), EGymsTestOutcome::Failed, 2.0, {}));
	Summary.Add(MakeResult(TEXT("Foo.Skip"), EGymsTestOutcome::Skipped, 0.5, {}));
	Summary.Add(MakeResult(TEXT("Foo.Hang"), EGymsTestOutcome::Unfinished, 0.25, {}));

	TestEqualExact(*this, TEXT("SummaryCountsEveryOutcome: tests"), Summary.Tests, 4);
	TestEqualExact(*this, TEXT("SummaryCountsEveryOutcome: failures (failed and unfinished)"), Summary.Failures, 2);
	TestEqualExact(*this, TEXT("SummaryCountsEveryOutcome: skipped"), Summary.Skipped, 1);
	TestTrue(TEXT("SummaryCountsEveryOutcome: time"), FMath::IsNearlyEqual(Summary.Time, 3.75));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportShortFailureMessage, "GymsTestReport.JUnit.FailureMessageIsFirstLineShortened", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportShortFailureMessage::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	const FString LongFirstLine = FString::ChrN(250, TEXT('x'));
	const FString Report = Format(TEXT("ShortFailureMessage"), {MakeResult(TEXT("Foo.Bar"), EGymsTestOutcome::Failed, 1.0, {
		MakeEntry(EAutomationEventType::Error, LongFirstLine + TEXT("\nSecond line"), At(0))
	})});

	TestTrue(TEXT("FailureMessageIsFirstLineShortened: message attribute"), Report.Contains(TEXT("<failure message=\"") + FString::ChrN(200, TEXT('x')) + TEXT("...\">"), ESearchCase::CaseSensitive));
	TestTrue(TEXT("FailureMessageIsFirstLineShortened: content keeps the whole message"), Report.Contains(TEXT("Error: ") + LongFirstLine + TEXT("\nSecond line\n</failure>"), ESearchCase::CaseSensitive));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportAttributeWhitespace, "GymsTestReport.JUnit.AttributeWhitespaceIsEscaped", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportAttributeWhitespace::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	FGymsTestCaseResult Result = MakeResult(TEXT("Foo.Bar"), EGymsTestOutcome::Passed, 1.0, {
		MakeEntry(EAutomationEventType::Info, TEXT("Column\tvalue"), At(0))
	});
	Result.DisplayName = TEXT("Bar\tBaz\r\nQux");
	const FString Report = Format(TEXT("AttributeWhitespace"), {Result});

	TestTrue(TEXT("AttributeWhitespaceIsEscaped: name attribute"), Report.Contains(TEXT("name=\"Bar&#9;Baz&#13;&#10;Qux\""), ESearchCase::CaseSensitive));
	TestTrue(TEXT("AttributeWhitespaceIsEscaped: element content keeps the tab"), Report.Contains(TEXT("Qux] Column\tvalue</msg>"), ESearchCase::CaseSensitive));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportLogLimit, "GymsTestReport.JUnit.SuiteLogKeepsFiftyMessagesPerTest", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportLogLimit::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	TArray<FAutomationExecutionEntry> Entries;
	for (int32 EntryIndex = 0; EntryIndex < 55; ++EntryIndex)
	{
		Entries.Add(MakeEntry(EAutomationEventType::Info, FString::Printf(TEXT("Message %d"), EntryIndex), At(EntryIndex)));
	}
	const FString Report = Format(TEXT("LogLimit"), {MakeResult(TEXT("Foo.Bar"), EGymsTestOutcome::Passed, 1.0, Entries)});

	TestEqualExact(*this, TEXT("SuiteLogKeepsFiftyMessagesPerTest: message count"), CountOccurrences(Report, TEXT("<msg ")), 51);
	TestTrue(TEXT("SuiteLogKeepsFiftyMessagesPerTest: last kept message"), Report.Contains(TEXT("[Bar] Message 49</msg>"), ESearchCase::CaseSensitive));
	TestFalse(TEXT("SuiteLogKeepsFiftyMessagesPerTest: first omitted message"), Report.Contains(TEXT("[Bar] Message 50</msg>"), ESearchCase::CaseSensitive));
	TestTrue(TEXT("SuiteLogKeepsFiftyMessagesPerTest: omitted count"), Report.Contains(TEXT("<msg sev=\"0\" time=\"50.000\">[Bar] 5 more messages not shown</msg>"), ESearchCase::CaseSensitive));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportSortedSuites, "GymsTestReport.JUnit.SuitesAreSortedByName", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportSortedSuites::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	const FString Report = Format(TEXT("SortedSuites"), {
		MakeResult(TEXT("Zeta.A"), EGymsTestOutcome::Passed, 1.0, {}),
		MakeResult(TEXT("Alpha.B"), EGymsTestOutcome::Passed, 1.0, {})
	});

	const int32 AlphaIndex = Report.Find(TEXT("<testsuite name=\"Alpha\""), ESearchCase::CaseSensitive);
	const int32 ZetaIndex = Report.Find(TEXT("<testsuite name=\"Zeta\""), ESearchCase::CaseSensitive);
	if (!TestTrue(TEXT("SuitesAreSortedByName: both suites written"), AlphaIndex != INDEX_NONE && ZetaIndex != INDEX_NONE))
	{
		return true;
	}
	TestTrue(TEXT("SuitesAreSortedByName: Alpha before Zeta"), AlphaIndex < ZetaIndex);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportSuiteIsolation, "GymsTestReport.JUnit.EachSuiteLogHoldsOnlyItsOwnTests", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportSuiteIsolation::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	const FString Report = Format(TEXT("SuiteIsolation"), {
		MakeResult(TEXT("Alpha.A"), EGymsTestOutcome::Passed, 1.0, {MakeEntry(EAutomationEventType::Info, TEXT("alpha message"), At(0))}),
		MakeResult(TEXT("Zeta.B"), EGymsTestOutcome::Passed, 1.0, {MakeEntry(EAutomationEventType::Info, TEXT("zeta message"), At(1))})
	});

	TArray<FString> Suites;
	Report.ParseIntoArray(Suites, TEXT("</testsuite>"));
	if (!GymsJUnitReportTests::TestEqualExact(*this, TEXT("EachSuiteLogHoldsOnlyItsOwnTests: two suites plus the closing tag"), Suites.Num(), 3))
	{
		return true;
	}
	TestTrue(TEXT("EachSuiteLogHoldsOnlyItsOwnTests: Alpha has its message"), Suites[0].Contains(TEXT("[A] alpha message"), ESearchCase::CaseSensitive));
	TestFalse(TEXT("EachSuiteLogHoldsOnlyItsOwnTests: Alpha lacks Zeta's message"), Suites[0].Contains(TEXT("[B] zeta message"), ESearchCase::CaseSensitive));
	TestTrue(TEXT("EachSuiteLogHoldsOnlyItsOwnTests: Zeta has its message"), Suites[1].Contains(TEXT("[B] zeta message"), ESearchCase::CaseSensitive));
	TestFalse(TEXT("EachSuiteLogHoldsOnlyItsOwnTests: Zeta lacks Alpha's message"), Suites[1].Contains(TEXT("[A] alpha message"), ESearchCase::CaseSensitive));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportSuiteCounts, "GymsTestReport.JUnit.SuiteCountsAndTimeCoverEveryOutcome", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportSuiteCounts::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	FGymsTestCaseResult Unfinished = MakeResult(TEXT("Foo.Hang"), EGymsTestOutcome::Unfinished, 0.25, {});
	Unfinished.UnfinishedStateName = TEXT("InProcess");
	const FString Report = Format(TEXT("SuiteCounts"), {
		MakeResult(TEXT("Foo.Pass"), EGymsTestOutcome::Passed, 1.0, {}),
		MakeResult(TEXT("Foo.Fail"), EGymsTestOutcome::Failed, 2.0, {MakeEntry(EAutomationEventType::Error, TEXT("Broken"), At(0))}),
		MakeResult(TEXT("Foo.Skip"), EGymsTestOutcome::Skipped, 0.5, {}),
		Unfinished
	});

	TestTrue(TEXT("SuiteCountsAndTimeCoverEveryOutcome: suite attributes"), Report.Contains(TEXT("tests=\"4\" failures=\"2\" errors=\"0\" skipped=\"1\" time=\"3.750\""), ESearchCase::CaseSensitive));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportHostname, "GymsTestReport.JUnit.HostnameIsWrittenOnEverySuite", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportHostname::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	const FString Report = Format(TEXT("Hostname"), {
		MakeResult(TEXT("Alpha.A"), EGymsTestOutcome::Passed, 1.0, {}),
		MakeResult(TEXT("Zeta.B"), EGymsTestOutcome::Passed, 1.0, {})
	});

	GymsJUnitReportTests::TestEqualExact(*this, TEXT("HostnameIsWrittenOnEverySuite: hostname count"), CountOccurrences(Report, TEXT("hostname=\"HOST\"")), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportEmptyInput, "GymsTestReport.JUnit.EmptyInputGivesEmptyString", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportEmptyInput::RunTest(const FString& Parameters)
{
	using namespace GymsJUnitReportTests;

	GymsJUnitReportTests::TestEqualExact(*this, TEXT("EmptyInputGivesEmptyString: report"), Format(TEXT("EmptyInput"), {}), FString());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGymsJUnitReportSuiteName, "GymsTestReport.JUnit.GetSuiteNameGroupsTestPaths", GymsJUnitReportTests::Flags)
bool FGymsJUnitReportSuiteName::RunTest(const FString& Parameters)
{
	GymsJUnitReportTests::TestEqualExact(*this, TEXT("GetSuiteNameGroupsTestPaths: Gyms functional test"), GymsJUnitReport::GetSuiteName(TEXT("Project.Functional Tests.Gyms.1-Essential.Post.PostTest")), FString(TEXT("Gyms")));
	GymsJUnitReportTests::TestEqualExact(*this, TEXT("GetSuiteNameGroupsTestPaths: Wwise area"), GymsJUnitReport::GetSuiteName(TEXT("Wwise.Concurrency.ExecutionQueue")), FString(TEXT("Wwise.Concurrency")));
	GymsJUnitReportTests::TestEqualExact(*this, TEXT("GetSuiteNameGroupsTestPaths: Wwise without area"), GymsJUnitReport::GetSuiteName(TEXT("Wwise.Smoke")), FString(TEXT("Wwise")));
	GymsJUnitReportTests::TestEqualExact(*this, TEXT("GetSuiteNameGroupsTestPaths: no dot"), GymsJUnitReport::GetSuiteName(TEXT("NoDot")), FString(TEXT("Default")));
	GymsJUnitReportTests::TestEqualExact(*this, TEXT("GetSuiteNameGroupsTestPaths: first segment"), GymsJUnitReport::GetSuiteName(TEXT("GymsTestReport.JUnit.Case")), FString(TEXT("GymsTestReport")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
