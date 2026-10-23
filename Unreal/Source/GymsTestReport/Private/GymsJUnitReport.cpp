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

#include "Misc/Paths.h"
#include "XmlFile.h"

namespace GymsJUnitReport
{
	namespace
	{
		static_assert(static_cast<int32>(EAutomationEventType::Info) == 0, "Unreal message level Info does not match RoboQA");
		static_assert(static_cast<int32>(EAutomationEventType::Warning) == 1, "Unreal message level Warning does not match RoboQA");
		static_assert(static_cast<int32>(EAutomationEventType::Error) == 2, "Unreal message level Error does not match RoboQA");

		const TCHAR* const EmptyReportTemplate = TEXT("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\r\n<testsuites>\r\n</testsuites>");
		const TCHAR* const GymsFunctionalTestPrefix = TEXT("Project.Functional Tests.Gyms");
		const TCHAR* const FunctionalTestPrefix = TEXT("Project.Functional Tests.");
		const TCHAR* const WwiseSuiteName = TEXT("Wwise");
		const TCHAR* const DefaultSuiteName = TEXT("Default");
		const TCHAR* const FailedWithoutErrorMessage = TEXT("Test failed without an error message");
		const int32 MaxFailureMessageLength = 200;
		const int32 MaxLogMessagesPerTest = 50;

		struct FSuiteLogMessage
		{
			int32 Severity = 0;
			double SecondsAfterSuiteStart = 0.0;
			FString Text;
		};

		bool HasTimestamp(const FAutomationExecutionEntry& Entry)
		{
			return Entry.Timestamp.GetTicks() != 0;
		}

		const TCHAR* GetSeverityLabel(EAutomationEventType Type)
		{
			switch (Type)
			{
			case EAutomationEventType::Warning:
				return TEXT("Warning");
			case EAutomationEventType::Error:
				return TEXT("Error");
			default:
				return TEXT("Info");
			}
		}

		FString FormatFailureLog(const TArray<FAutomationExecutionEntry>& Entries)
		{
			FString FailureLog = TEXT("\n");
			for (const FAutomationExecutionEntry& Entry : Entries)
			{
				FailureLog += FString::Printf(TEXT("[%s] %s: %s"), *Entry.Timestamp.ToString(TEXT("%H:%M:%S.%s")), GetSeverityLabel(Entry.Event.Type), *Entry.Event.Message);
				if (!Entry.Filename.IsEmpty())
				{
					FailureLog += FString::Printf(TEXT(" (%s:%d)"), *FPaths::GetCleanFilename(Entry.Filename), Entry.LineNumber);
				}
				FailureLog += TEXT("\n");
			}
			return FailureLog;
		}

		// The first line of Message, cut to MaxFailureMessageLength; the failure content keeps the whole text.
		FString ShortenFailureMessage(const FString& Message)
		{
			int32 LineEndIndex = Message.Len();
			for (int32 CharacterIndex = 0; CharacterIndex < Message.Len(); ++CharacterIndex)
			{
				if (Message[CharacterIndex] == TEXT('\n') || Message[CharacterIndex] == TEXT('\r'))
				{
					LineEndIndex = CharacterIndex;
					break;
				}
			}

			FString FirstLine = Message.Left(LineEndIndex);
			if (FirstLine.Len() > MaxFailureMessageLength)
			{
				FirstLine = FirstLine.Left(MaxFailureMessageLength) + TEXT("...");
			}
			return FirstLine;
		}

		FString GetFailureMessage(const FGymsTestCaseResult& Result)
		{
			if (Result.Outcome == EGymsTestOutcome::Unfinished)
			{
				return FString::Printf(TEXT("Test ended in state %s"), *Result.UnfinishedStateName);
			}
			for (const FAutomationExecutionEntry& Entry : Result.Entries)
			{
				if (Entry.Event.Type == EAutomationEventType::Error && !Entry.Event.Message.IsEmpty())
				{
					return ShortenFailureMessage(Entry.Event.Message);
				}
			}
			return FailedWithoutErrorMessage;
		}

		bool IsHighSurrogate(uint32 Character)
		{
			return Character >= 0xD800 && Character <= 0xDBFF;
		}

		bool IsLowSurrogate(uint32 Character)
		{
			return Character >= 0xDC00 && Character <= 0xDFFF;
		}

		// Escapes the XML markup characters and drops the characters XML 1.0 forbids: one of them makes RoboQA reject the whole report.
		// In an attribute, tab, LF and CR are escaped too: XML parsers turn raw ones into spaces.
		FString EscapeXml(const FString& Text, bool bIsAttribute)
		{
			FString EscapedText;
			EscapedText.Reserve(Text.Len());
			for (int32 CharacterIndex = 0; CharacterIndex < Text.Len(); ++CharacterIndex)
			{
				const TCHAR Character = Text[CharacterIndex];
				const uint32 CodeUnit = static_cast<uint32>(Character);
				switch (Character)
				{
				case TEXT('&'):
					EscapedText += TEXT("&amp;");
					continue;
				case TEXT('"'):
					EscapedText += TEXT("&quot;");
					continue;
				case TEXT('\''):
					EscapedText += TEXT("&apos;");
					continue;
				case TEXT('<'):
					EscapedText += TEXT("&lt;");
					continue;
				case TEXT('>'):
					EscapedText += TEXT("&gt;");
					continue;
				case TEXT('\t'):
				case TEXT('\n'):
				case TEXT('\r'):
					if (bIsAttribute)
					{
						EscapedText += FString::Printf(TEXT("&#%u;"), CodeUnit);
					}
					else
					{
						EscapedText.AppendChar(Character);
					}
					continue;
				default:
					break;
				}

				if (CodeUnit < 0x20 || CodeUnit == 0xFFFE || CodeUnit == 0xFFFF || IsLowSurrogate(CodeUnit))
				{
					continue;
				}
				if (IsHighSurrogate(CodeUnit))
				{
					if (CharacterIndex + 1 < Text.Len() && IsLowSurrogate(static_cast<uint32>(Text[CharacterIndex + 1])))
					{
						EscapedText.AppendChar(Character);
						EscapedText.AppendChar(Text[++CharacterIndex]);
					}
					continue;
				}
				EscapedText.AppendChar(Character);
			}
			return EscapedText;
		}

		void XmlNodeToString(const FXmlNode& Node, const FString& Indent, FString& Output)
		{
			Output += Indent + FString::Printf(TEXT("<%s"), *Node.GetTag());
			for (const FXmlAttribute& Attribute : Node.GetAttributes())
			{
				Output += FString::Printf(TEXT(" %s=\"%s\""), *Attribute.GetTag(), *EscapeXml(Attribute.GetValue(), true));
			}

			const FXmlNode* FirstChildNode = Node.GetFirstChildNode();
			if (FirstChildNode == nullptr)
			{
				const FString& Content = Node.GetContent();
				if (Content.Len() == 0)
				{
					Output += TEXT(" />") LINE_TERMINATOR;
				}
				else
				{
					Output += TEXT(">") + EscapeXml(Content, false) + FString::Printf(TEXT("</%s>"), *Node.GetTag()) + LINE_TERMINATOR;
				}
			}
			else
			{
				Output += TEXT(">") LINE_TERMINATOR;
				for (const FXmlNode* ChildNode = FirstChildNode; ChildNode != nullptr; ChildNode = ChildNode->GetNextNode())
				{
					XmlNodeToString(*ChildNode, Indent + TEXT("\t"), Output);
				}
				Output += Indent + FString::Printf(TEXT("</%s>"), *Node.GetTag()) + LINE_TERMINATOR;
			}
		}

		void AppendTestCase(FXmlNode& SuiteNode, const FGymsTestCaseResult& Result)
		{
			SuiteNode.AppendChildNode(TEXT("testcase"));
			FXmlNode* CaseNode = SuiteNode.GetChildrenNodes().Last();

			FString Status = TEXT("run");
			switch (Result.Outcome)
			{
			case EGymsTestOutcome::Failed:
			case EGymsTestOutcome::Unfinished:
				// Without a <failure> node the test is imported as passed.
				CaseNode->AppendChildNode(TEXT("failure"), FormatFailureLog(Result.Entries), {{TEXT("message"), GetFailureMessage(Result)}});
				break;
			case EGymsTestOutcome::Skipped:
				CaseNode->AppendChildNode(TEXT("skipped"));
				Status = TEXT("skip");
				break;
			default:
				break;
			}

			CaseNode->SetAttributes({
				{TEXT("name"), Result.DisplayName},
				{TEXT("classname"), Result.FullPath},
				{TEXT("time"), FString::Printf(TEXT("%.3f"), Result.Duration)},
				{TEXT("status"), Status}
			});
		}

		void AppendTestSuite(FXmlNode& RootNode, const FString& SuiteName, const TArray<const FGymsTestCaseResult*>& SuiteResults, const FString& Hostname, const FDateTime& FallbackTimestamp)
		{
			// RoboQA reads each <msg> time as seconds after the suite timestamp.
			FDateTime SuiteStart = FDateTime::MaxValue();
			for (const FGymsTestCaseResult* Result : SuiteResults)
			{
				for (const FAutomationExecutionEntry& Entry : Result->Entries)
				{
					if (HasTimestamp(Entry))
					{
						SuiteStart = FMath::Min(SuiteStart, Entry.Timestamp);
					}
				}
			}
			if (SuiteStart == FDateTime::MaxValue())
			{
				SuiteStart = FallbackTimestamp;
			}

			RootNode.AppendChildNode(TEXT("testsuite"));
			FXmlNode* SuiteNode = RootNode.GetChildrenNodes().Last();

			FGymsTestRunSummary SuiteSummary;
			TArray<FSuiteLogMessage> SuiteLogMessages;
			for (const FGymsTestCaseResult* Result : SuiteResults)
			{
				AppendTestCase(*SuiteNode, *Result);
				SuiteSummary.Add(*Result);

				const int32 KeptEntryCount = FMath::Min(Result->Entries.Num(), MaxLogMessagesPerTest);
				for (int32 EntryIndex = 0; EntryIndex < KeptEntryCount; ++EntryIndex)
				{
					const FAutomationExecutionEntry& Entry = Result->Entries[EntryIndex];
					SuiteLogMessages.Add({
						static_cast<int32>(Entry.Event.Type),
						HasTimestamp(Entry) ? (Entry.Timestamp - SuiteStart).GetTotalSeconds() : 0.0,
						FString::Printf(TEXT("[%s] %s"), *Result->DisplayName, *Entry.Event.Message)
					});
				}
				if (Result->Entries.Num() > KeptEntryCount)
				{
					const FAutomationExecutionEntry& FirstOmittedEntry = Result->Entries[KeptEntryCount];
					SuiteLogMessages.Add({
						static_cast<int32>(EAutomationEventType::Info),
						HasTimestamp(FirstOmittedEntry) ? (FirstOmittedEntry.Timestamp - SuiteStart).GetTotalSeconds() : 0.0,
						FString::Printf(TEXT("[%s] %d more messages not shown"), *Result->DisplayName, Result->Entries.Num() - KeptEntryCount)
					});
				}
			}

			if (SuiteLogMessages.Num() > 0)
			{
				SuiteNode->AppendChildNode(TEXT("log"));
				FXmlNode* LogNode = SuiteNode->GetChildrenNodes().Last();
				for (const FSuiteLogMessage& LogMessage : SuiteLogMessages)
				{
					LogNode->AppendChildNode(TEXT("msg"), LogMessage.Text, {
						{TEXT("sev"), FString::FromInt(LogMessage.Severity)},
						{TEXT("time"), FString::Printf(TEXT("%.3f"), LogMessage.SecondsAfterSuiteStart)}
					});
				}
			}

			SuiteNode->SetAttributes({
				{TEXT("name"), SuiteName},
				{TEXT("timestamp"), SuiteStart.ToIso8601()},
				{TEXT("tests"), FString::FromInt(SuiteSummary.Tests)},
				{TEXT("failures"), FString::FromInt(SuiteSummary.Failures)},
				{TEXT("errors"), TEXT("0")},
				{TEXT("skipped"), FString::FromInt(SuiteSummary.Skipped)},
				{TEXT("time"), FString::Printf(TEXT("%.3f"), SuiteSummary.Time)},
				{TEXT("hostname"), Hostname}
			});
		}
	}

	FString Format(const TArray<FGymsTestCaseResult>& Results, const FString& Hostname, const FDateTime& FallbackTimestamp)
	{
		if (Results.Num() == 0)
		{
			return FString();
		}

		TMap<FString, TArray<const FGymsTestCaseResult*>> TestSuites;
		for (const FGymsTestCaseResult& Result : Results)
		{
			TestSuites.FindOrAdd(GetSuiteName(Result.FullPath)).Add(&Result);
		}
		TestSuites.KeySort(TLess<FString>());

		FXmlFile XmlFile(EmptyReportTemplate, EConstructMethod::ConstructFromBuffer);
		FXmlNode* RootNode = XmlFile.GetRootNode();
		if (RootNode == nullptr)
		{
			return FString();
		}

		for (const TPair<FString, TArray<const FGymsTestCaseResult*>>& Suite : TestSuites)
		{
			AppendTestSuite(*RootNode, Suite.Key, Suite.Value, Hostname, FallbackTimestamp);
		}

		FString Report = TEXT("<?xml version=\"1.0\" encoding=\"UTF-8\"?>") LINE_TERMINATOR;
		XmlNodeToString(*RootNode, FString(), Report);
		return Report;
	}

	FString GetSuiteName(const FString& FullPath)
	{
		FString Path = FullPath;
		if (Path.StartsWith(GymsFunctionalTestPrefix))
		{
			Path.RemoveFromStart(FunctionalTestPrefix);
		}

		int32 DotIndex;
		if (!Path.FindChar(TEXT('.'), DotIndex))
		{
			return DefaultSuiteName;
		}

		const FString FirstSegment = Path.Left(DotIndex);
		if (FirstSegment == WwiseSuiteName)
		{
			const int32 SecondDotIndex = Path.Find(TEXT("."), ESearchCase::CaseSensitive, ESearchDir::FromStart, DotIndex + 1);
			if (SecondDotIndex != INDEX_NONE)
			{
				return Path.Left(SecondDotIndex);
			}
		}
		return FirstSegment;
	}
}
