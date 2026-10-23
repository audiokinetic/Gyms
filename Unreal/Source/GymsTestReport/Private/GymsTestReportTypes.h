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

#pragma once

#include "CoreMinimal.h"
#include "Misc/AutomationEvent.h"

class IAutomationReport;
enum class EAutomationState : uint8;

enum class EGymsTestOutcome : uint8
{
	Passed,
	Failed,
	Skipped,
	Unfinished
};

/** One automation test result as plain data, so tests can build one without an IAutomationReport. */
struct FGymsTestCaseResult
{
	FString FullPath;
	FString DisplayName;
	EGymsTestOutcome Outcome = EGymsTestOutcome::Passed;
	FString UnfinishedStateName;
	double Duration = 0.0;
	TArray<FAutomationExecutionEntry> Entries;
};

/** Totals of a group of results. A failed or unfinished test counts as a failure. */
struct FGymsTestRunSummary
{
	int32 Tests = 0;
	int32 Failures = 0;
	int32 Skipped = 0;
	double Time = 0.0;

	void Add(const FGymsTestCaseResult& Result);
};

namespace GymsTestResults
{
	/** Report outcome of a test that ended in State: anything but Success, Fail, Skipped and NotRun is Unfinished. */
	EGymsTestOutcome GetTestOutcome(EAutomationState State);

	FString GetAutomationStateName(EAutomationState State);

	/** One result per leaf test of the report trees, in tree order (cluster 0, pass 0). */
	TArray<FGymsTestCaseResult> CollectTestCaseResults(const TArray<TSharedPtr<IAutomationReport>>& Reports);
}
