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

#include "GymsTestReportSettings.h"
#include "IAutomationControllerManager.h"
#include "Modules/ModuleInterface.h"

/**
 * Writes the automation test results as a JUnit XML report and sends it to RoboQA Central.
 * Inactive unless the command line has -RoboQAServer=<address> and -RoboQARunId=<id> (send and save
 * to Saved/), or -RoboQAReportPath=<file> (save to that file).
 * -RoboQAPlatform=<RoboQA platform name> is required to send from platforms other than Windows, Mac,
 * iOS, tvOS and Android.
 */
class FGymsTestReportModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	FDelegateHandle OnTestsCompleteHandle;
	IAutomationControllerManagerPtr AutomationController;
	FGymsTestReportSettings Settings;
};
