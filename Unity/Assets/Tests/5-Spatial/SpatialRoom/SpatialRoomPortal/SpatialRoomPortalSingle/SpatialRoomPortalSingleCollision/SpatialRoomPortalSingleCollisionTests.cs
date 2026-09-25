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

using NUnit.Framework;
using System.Collections;
using UnityEngine;
using UnityEngine.TestTools;

namespace Tests
{
	public class SpatialRoomPortalSingleCollisionTests : AcousticsGymTests
	{
		const string SceneName = "SpatialRoomPortalSingleCollision";


		const float MinPortalOcclusion = 0f;
		const float MaxPortalOcclusion = 1f;

		private float PortalOcclusionVariance;

		private AkRoomPortal _akRoomPortal;
		private SpatialRoomPortalManager _manager;

		private bool _initialPortalActive;
		private float _initialPortalOcclusionValue;


		[UnityTest]
		public IEnumerator SpatialRoomPortalSingleCollision_Tests()
		{
			yield return StartTest(SceneName);

			InitializeParams();

			yield return PostEventTest("SpatialEmitter");
			PortalToggleTest();
			PortalOcclusionTest();
			RandomizeAndResetTest();

			yield return FinishTest(SceneName);
		}

		private void InitializeParams()
		{
			_akRoomPortal = GameObject.FindFirstObjectByType<AkRoomPortal>();
			_manager = SpatialRoomPortalManager.Instance;

			// Get portal occlusion variation
			var paramButtons = Object.FindObjectsByType<SpatialRoomPortalParams_Interact>(FindObjectsSortMode.None);
			foreach (var paramButton in paramButtons)
			{
				if (paramButton.Parameter == SpatialRoomPortalManager.PortalParameters.Occlusion && paramButton.Variation > 0f)
				{
					PortalOcclusionVariance = paramButton.Variation;
					break;
				}
			}

			_initialPortalActive = _akRoomPortal.portalActive;
			_initialPortalOcclusionValue = SpatialRoomPortalManager.Instance.CurrentPortalOcclusionValue;
		}

		private void PortalToggleTest()
		{
			_manager.TogglePortal();
			Assert.AreEqual(!_initialPortalActive, _akRoomPortal.portalActive);
			_manager.TogglePortal();
			Assert.AreEqual(_initialPortalActive, _akRoomPortal.portalActive);
			LogOutput("Toggle portal: ", true);
		}

		private void PortalOcclusionTest()
		{
			Debug.Log("Portal Occlusion:");
			TestAllFloatVariations(
				() => _manager.CurrentPortalOcclusionValue,
				+PortalOcclusionVariance, 
				-PortalOcclusionVariance,
				() => _manager.IncreaseOcclusionValue(PortalOcclusionVariance), 
				() => _manager.IncreaseOcclusionValue(-PortalOcclusionVariance),
				MinPortalOcclusion, MaxPortalOcclusion);

			LogOutput("Portal Occlusion Variation: ", true);
		}

		private void RandomizeAndResetTest()
		{
			_manager.RandomizeParams();
			_manager.ResetParams();

			Assert.AreEqual(_initialPortalActive, _akRoomPortal.portalActive);
			Assert.AreEqual(_initialPortalOcclusionValue, _manager.CurrentPortalOcclusionValue);

			LogOutput("Randomize and reset: ", true);
		}
	}
}
