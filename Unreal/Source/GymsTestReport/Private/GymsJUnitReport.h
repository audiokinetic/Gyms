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
#include "GymsTestReportTypes.h"

namespace GymsJUnitReport
{
	/**
	 * JUnit XML accepted by RoboQA Central: one <testsuite> per GetSuiteName group, sorted by name, each with a <log>
	 * of every entry of its tests; a failed or unfinished test holds one <failure> with its whole log.
	 * Returns an empty string when Results is empty. FallbackTimestamp dates a suite whose tests have no entries.
	 */
	FString Format(const TArray<FGymsTestCaseResult>& Results, const FString& Hostname, const FDateTime& FallbackTimestamp);

	/** "Wwise.<Area>" for a Wwise test path, otherwise its first segment; "Default" for a path without a dot. */
	FString GetSuiteName(const FString& FullPath);
}
