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

#include "GymsTestReportTypes.h"

#include "AutomationState.h"
#include "IAutomationReport.h"

void FGymsTestRunSummary::Add(const FGymsTestCaseResult& Result)
{
	++Tests;
	Failures += (Result.Outcome == EGymsTestOutcome::Failed || Result.Outcome == EGymsTestOutcome::Unfinished) ? 1 : 0;
	Skipped += Result.Outcome == EGymsTestOutcome::Skipped ? 1 : 0;
	Time += Result.Duration;
}

namespace GymsTestResults
{
	namespace
	{
		const int32 ClusterIndex = 0;
		const int32 PassIndex = 0;

		FGymsTestCaseResult ToTestCaseResult(IAutomationReport& Report)
		{
			const EAutomationState State = Report.GetState(ClusterIndex, PassIndex);
			const FAutomationTestResults& Results = Report.GetResults(ClusterIndex, PassIndex);

			FGymsTestCaseResult Result;
			Result.FullPath = Report.GetFullTestPath();
			Result.DisplayName = Report.GetDisplayName();
			Result.Duration = Results.Duration;
			Result.Entries = Results.GetEntries();
			Result.Outcome = GetTestOutcome(State);
			if (Result.Outcome == EGymsTestOutcome::Unfinished)
			{
				Result.UnfinishedStateName = GetAutomationStateName(State);
			}
			return Result;
		}

		void CollectResults(const TSharedPtr<IAutomationReport>& Report, TArray<FGymsTestCaseResult>& OutResults)
		{
			if (!Report.IsValid())
			{
				return;
			}

			if (!Report->IsParent())
			{
				OutResults.Add(ToTestCaseResult(*Report));
				return;
			}

			for (const TSharedPtr<IAutomationReport>& Child : Report->GetChildReports())
			{
				CollectResults(Child, OutResults);
			}
		}
	}

	EGymsTestOutcome GetTestOutcome(EAutomationState State)
	{
		switch (State)
		{
		case EAutomationState::Success:
			return EGymsTestOutcome::Passed;
		case EAutomationState::Fail:
			return EGymsTestOutcome::Failed;
		case EAutomationState::NotRun:
		case EAutomationState::Skipped:
			return EGymsTestOutcome::Skipped;
		default:
			return EGymsTestOutcome::Unfinished;
		}
	}

	FString GetAutomationStateName(EAutomationState State)
	{
		switch (State)
		{
		case EAutomationState::NotRun:
			return TEXT("NotRun");
		case EAutomationState::InProcess:
			return TEXT("InProcess");
		case EAutomationState::Fail:
			return TEXT("Fail");
		case EAutomationState::Success:
			return TEXT("Success");
		case EAutomationState::Skipped:
			return TEXT("Skipped");
		default:
			return FString::FromInt(static_cast<int32>(State));
		}
	}

	TArray<FGymsTestCaseResult> CollectTestCaseResults(const TArray<TSharedPtr<IAutomationReport>>& Reports)
	{
		TArray<FGymsTestCaseResult> Results;
		for (const TSharedPtr<IAutomationReport>& Report : Reports)
		{
			CollectResults(Report, Results);
		}
		return Results;
	}
}
