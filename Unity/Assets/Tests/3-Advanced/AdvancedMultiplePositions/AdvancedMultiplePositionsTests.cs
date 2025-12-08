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

using System.Collections;
using AK.Wwise;
using NUnit.Framework;
using UnityEngine;
using UnityEngine.TestTools;

namespace Tests
{
    public class AdvancedMultiplePositionsTests : GymTests
    {
        const string SceneName = "AdvancedMultiplePositions";
        [UnityTest]
        public IEnumerator AdvancedMultiplePositions_Tests()
        {
            yield return StartTest(SceneName);

            GameObject testObject = GameObject.Find("Cylinder");
            var button = testObject.GetComponent<AdvancedMultiplePositions_Interact>();

            // Left speaker
            GameObject ambientLeft = button.ambientLeft;
            // Right speaker
            GameObject ambientRight = button.ambientRight;
 
            // GameParameter which corresponds to the bus volume on the AkChannelEmitter bus
            RTPC busVolumeRTPC = button.gameParameter;
            float busVolumeRTPCVal = 0.0f;
            GameObject playerObject = GameObject.Find("FPSController");
            var characterController = playerObject.GetComponent<CharacterController>();

            // Go to the left speaker, this one is silent
            characterController.Move(ambientLeft.transform.position - playerObject.transform.position);
            yield return null;
 
            // Set positions and start play
            button.Interact();

            // Poll until the game parameter reaches the expected value or timeout
            float timeout = 2.0f;
            float elapsed = 0f;
            while (elapsed < timeout)
            {
                yield return null;
                AkUnitySoundEngine.RenderAudio();
                busVolumeRTPCVal = busVolumeRTPC.GetGlobalValue();
                if (Mathf.Approximately(busVolumeRTPCVal, -96.0f))
                    break;
                elapsed += Time.deltaTime;
            }
            Assert.AreEqual(-96.0f, busVolumeRTPCVal, 0.0001);

            // Go to the right speaker, this one is emitting a tone
            characterController.Move(ambientRight.transform.position - playerObject.transform.position);
            yield return null;

            // Poll until RTPC shows audio (greater than silence) or timeout
            elapsed = 0f;
            while (elapsed < timeout)
            {
                yield return null;
                AkUnitySoundEngine.RenderAudio();
                busVolumeRTPCVal = busVolumeRTPC.GetGlobalValue();
                if (busVolumeRTPCVal > -96.0f)
                    break;
                elapsed += Time.deltaTime;
            }
 
            // Should be louder than silence
            Assert.Greater(busVolumeRTPCVal, -96.0f);

            // Stop playing the sound
            button.Interact();

            yield return FinishTest(SceneName);
        }
    }
}
