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

using UnrealBuildTool;

public class GymsTestReport : ModuleRules
{
	public GymsTestReport(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core"
		});

		PrivateDependencyModuleNames.AddRange(new string[] {
			"AutomationController",
			"AutomationTest",
			"CoreUObject",
			"XmlParser",
			"HTTP",
			"Json"
		});

		// RoboQA build configuration code of the Wwise SDK configuration this target links (see WwiseUEPlatform.WwiseConfiguration).
		string RoboQABuildConfig;
		switch (Target.Configuration)
		{
			case UnrealTargetConfiguration.Debug:
			case UnrealTargetConfiguration.DebugGame:
				RoboQABuildConfig = "dbg";
				break;
			case UnrealTargetConfiguration.Test:
			case UnrealTargetConfiguration.Shipping:
				RoboQABuildConfig = "rel";
				break;
			default:
				RoboQABuildConfig = "pro";
				break;
		}
		PrivateDefinitions.Add("GYMS_ROBOQA_BUILD_CONFIG=\"" + RoboQABuildConfig + "\"");
	}
}
