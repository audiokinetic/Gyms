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

using AK.Wwise;
using NUnit.Framework;
using System;
using System.Collections;
using System.Linq;
using UnityEngine;

using RoomParameters = SpatialRoomSingleManager.RoomParameters;
using RoomParametersValues = SpatialRoomSingleManager.RoomParametersValues;

public class AcousticsRoomGymTests : AcousticsGymTests
{
	public struct RoomParameterVariations
	{
		public float ReverbLevelVariation;
		public float AuxSendVariation;
		public float TransmissionLossVariation;
		public float TransitionRegionWidthVariation;
	}

	const float MinReverbLevel = 0f;
	const float MinAuxSend = 0f;
	const float MinTransmissionLoss = 0f;
	const float MinTransitionRegionWidth = 0f;

	const float MaxReverbLevel = 1f;
	const float MaxAuxSend = 1f;
	const float MaxTransmissionLoss = 1f;
	const float MaxTransitionRegionWidth = float.MaxValue;

	private AkRoom _akRoom;
	private SpatialRoomSingleManager _manager;

	protected (RoomParametersValues, RoomParameterVariations) InitializeTest(string akRoomGameObjectName = "Room")
	{
		RoomParametersValues initialValues = GetInitialParameterValues(akRoomGameObjectName);
		RoomParameterVariations variations = GetButtonParameterVariations();
		return (initialValues, variations);
	}

	protected RoomParametersValues GetInitialParameterValues(string akRoomGameObjectName)
	{
		RoomParametersValues initialValues;

		_akRoom = GameObject.Find(akRoomGameObjectName).GetComponent<AkRoom>();
		_manager = SpatialRoomSingleManager.Instance;

		initialValues.RoomEnabled = _akRoom.enabled;
		initialValues.RoomToneEnabled = _manager.CurrentRoomToneEnabled;
		initialValues.AuxSendLevel = _akRoom.roomToneAuxSend;
		initialValues.ReverbLevel = _akRoom.reverbLevel;
		initialValues.TransmissionLoss = _akRoom.transmissionLoss;
		initialValues.ParentRoomEnabled = IsParentRoomEnabled();
		initialValues.ReverbZoneEnabled = _akRoom.enableReverbZone;
		initialValues.TransitionRegionWidth = _akRoom.transitionRegionWidth;

		// Find initial aux bus index
		initialValues.AuxBusIndex = 0;
		for (int i = 0; i < _manager.AuxBusses.Count; ++i)
		{
			if (_manager.AuxBusses[i] == _akRoom.reverbAuxBus)
			{
				initialValues.AuxBusIndex = i;
				break;
			}
		}

		return initialValues;
	}

	private bool IsParentRoomEnabled()
	{
		if (_akRoom.parentRoom != null)
			return _akRoom.parentRoom.enabled;
		else
			return false;
	}

	private bool IsAReverbZone()
	{
		if (_akRoom.enabled && _akRoom.enableReverbZone)
		{
			Assert.IsTrue(_akRoom.isAReverbZone);
			Assert.IsTrue(_akRoom.IsAReverbZoneInWwise);
			return true;
		}
		else
		{
			Assert.IsFalse(_akRoom.isAReverbZone);
			Assert.IsFalse(_akRoom.IsAReverbZoneInWwise);
			return false;
		}
	}

	private RoomParameterVariations GetButtonParameterVariations()
	{
		RoomParameterVariations variations;
		variations.TransmissionLossVariation = 0f;
		variations.AuxSendVariation = 0f;
		variations.ReverbLevelVariation = 0f;
		variations.TransitionRegionWidthVariation = 0f;

		var paramButtonList = GameObject.FindObjectsByType<SpatialRoomSingleParams_Interact>(FindObjectsSortMode.None);
		foreach (var paramButton in paramButtonList)
		{
			if (paramButton.Variation <= 0f) continue;

			switch (paramButton.Parameter)
			{
				case RoomParameters.TransmissionLoss:
					variations.TransmissionLossVariation = paramButton.Variation;
					break;

				case RoomParameters.AuxSendLevel:
					variations.AuxSendVariation = paramButton.Variation;
					break;

				case RoomParameters.ReverbLevel:
					variations.ReverbLevelVariation = paramButton.Variation;
					break;

				case RoomParameters.TransitionRegionWidth:
					variations.TransitionRegionWidthVariation = paramButton.Variation;
					break;
			}
		}

		return variations;
	}

	protected IEnumerator RunRoomParameterTestSuite(RoomParameters[] in_params, RoomParametersValues in_initialValues, RoomParameterVariations in_variations)
	{
		// Test randomize and reset
		RandomizeAndResetTest(in_params, in_initialValues);

		foreach (RoomParameters parameter in in_params)
		{
			switch (parameter)
			{
				case RoomParameters.RoomEnabled:
					bool testRoomToneChange = _akRoom.roomToneEvent.IsValid();
					bool testReverbZoneChange = in_params.Contains(RoomParameters.ReverbZone);
					yield return ToggleRoomTest(testRoomToneChange, testReverbZoneChange);
					break;

				case RoomParameters.RoomTone:
					yield return ToggleRoomToneTest();
					break;

				case RoomParameters.ParentRoom:
					yield return ToggleParamTest(parameter, IsParentRoomEnabled, in_initialValues.ParentRoomEnabled);
					break;

				case RoomParameters.ReverbZone:
					yield return ToggleParamTest(parameter, IsAReverbZone, in_initialValues.ReverbZoneEnabled);
					break;

				case RoomParameters.ReverbLevel:
					Debug.Log("Reverb Level Variations:");
					TestAllFloatVariations(
						() => _akRoom.reverbLevel,
						+in_variations.ReverbLevelVariation,
						-in_variations.ReverbLevelVariation,
						() => _manager.IncreaseFloatValue(parameter, +in_variations.ReverbLevelVariation),
						() => _manager.IncreaseFloatValue(parameter, -in_variations.ReverbLevelVariation),
						MinReverbLevel, MaxReverbLevel);
					break;

				case RoomParameters.ReverbAuxBus:
					AuxBusCyclingTest(in_initialValues.AuxBusIndex);
					break;

				case RoomParameters.TransmissionLoss:
					Debug.Log("Transmission Loss Variations:");

					TestAllFloatVariations(
						() => _akRoom.transmissionLoss,
						+in_variations.TransmissionLossVariation,
						-in_variations.TransmissionLossVariation,
						() => _manager.IncreaseFloatValue(parameter, +in_variations.TransmissionLossVariation),
						() => _manager.IncreaseFloatValue(parameter, -in_variations.TransmissionLossVariation),
						MinTransmissionLoss, MaxTransmissionLoss);
					break;

				case RoomParameters.AuxSendLevel:
					Debug.Log("Aux Send Level Variations:");
					TestAllFloatVariations(
						() => _akRoom.roomToneAuxSend,
						+in_variations.AuxSendVariation,
						-in_variations.AuxSendVariation,
						() => _manager.IncreaseFloatValue(parameter, +in_variations.AuxSendVariation),
						() => _manager.IncreaseFloatValue(parameter, -in_variations.AuxSendVariation),
						MinAuxSend, MaxAuxSend);
					break;

				case RoomParameters.TransitionRegionWidth:
					Debug.Log("Transition Region Width Variations:");
					TestAllFloatVariations(
						() => _akRoom.transitionRegionWidth,
						+in_variations.TransitionRegionWidthVariation,
						-in_variations.TransitionRegionWidthVariation,
						() => _manager.IncreaseFloatValue(parameter, +in_variations.TransitionRegionWidthVariation),
						() => _manager.IncreaseFloatValue(parameter, -in_variations.TransitionRegionWidthVariation),
						MinTransitionRegionWidth, MaxTransitionRegionWidth);
					break;

				default:
					Assert.Fail($"Room Parameter {parameter} is unknown.");
					break;
			}

			_manager.ResetParams();
		}
	}

	protected IEnumerator PostRoomToneEventTest()
	{
		yield return PostEventTest(_akRoom.roomToneEvent, _akRoom.gameObject, "Room Tone posts: true");
	}

	private IEnumerator ToggleRoomToneTest()
	{
		yield return SingleToggleRoomToneTest();
		yield return SingleToggleRoomToneTest();
		LogOutput("Toggle RoomTone: ", true);
	}
	private IEnumerator SingleToggleRoomToneTest()
	{
		yield return WaitForEventToLoad(_akRoom.roomToneEvent);
		uint lastPlayingId = _akRoom.roomToneEvent.PlayingId;
		bool lastRoomToneEnabled = _manager.CurrentRoomToneEnabled;

		uint expectedId = lastRoomToneEnabled ? lastPlayingId : PostSilence() + 1;
		_manager.ToggleParam(RoomParameters.RoomTone);

		Assert.AreEqual(!lastRoomToneEnabled, _manager.CurrentRoomToneEnabled);
		Assert.AreEqual(expectedId, _akRoom.roomToneEvent.PlayingId);
	}

	private void AuxBusCyclingTest(int initialAuxBusIndex)
	{
		int auxBussesCount = _manager.AuxBusses.Count;
		Assert.Greater(auxBussesCount, 1, "At least 2 aux busses are required to test cycling.");
		for (int i = 1; i <= auxBussesCount; ++i)
		{
			_manager.ChangeAuxBus();
			int expectedAuxBusIndex = (initialAuxBusIndex + i) % auxBussesCount;
			AuxBus expectedAuxBus = _manager.AuxBusses[expectedAuxBusIndex];
			Assert.AreEqual(expectedAuxBus, _akRoom.reverbAuxBus);
		}
		LogOutput("Cycle Reverb Aux Busses: ", true);
	}

	private IEnumerator ToggleRoomTest(bool testRoomToneChange, bool testReverbZoneChange)
	{
		// Start with Room, RoomTone and ReverbZone on
		if (!_akRoom.enabled) _manager.ToggleParam(RoomParameters.RoomEnabled);
		yield return null;
		Assert.IsTrue(_akRoom.enabled);

		if (testRoomToneChange)
		{
			if (!_manager.CurrentRoomToneEnabled) _manager.ToggleParam(RoomParameters.RoomTone);
			Assert.IsTrue(_manager.CurrentRoomToneEnabled);
		}

		if (testReverbZoneChange)
		{
			if (!_akRoom.enableReverbZone) _manager.ToggleParam(RoomParameters.ReverbZone);
			yield return null;
			Assert.IsTrue(IsAReverbZone());
		}

		// Room Off
		_manager.ToggleParam(RoomParameters.RoomEnabled);
		yield return null;

		Assert.IsFalse(_akRoom.enabled);

		if (testRoomToneChange)
		{
			Assert.IsFalse(_manager.CurrentRoomToneEnabled);
			// Test room tone stays off
			_manager.ToggleParam(RoomParameters.RoomTone);
			Assert.IsFalse(_manager.CurrentRoomToneEnabled);
		}

		if (testReverbZoneChange) 
		{
			Assert.IsFalse(IsAReverbZone());

			// Test reverb zone stays off when turning off
			_manager.ToggleParam(RoomParameters.ReverbZone);
			yield return null;
			Assert.IsFalse(IsAReverbZone());

			// Turn it back on
			_manager.ToggleParam(RoomParameters.ReverbZone);
			yield return null;
			Assert.IsFalse(IsAReverbZone());
		}

		// Room On
		_manager.ToggleParam(RoomParameters.RoomEnabled);
		yield return null;

		Assert.IsTrue(_akRoom.enabled);
		if (testRoomToneChange) Assert.IsFalse(_manager.CurrentRoomToneEnabled);
		if (testReverbZoneChange) Assert.IsTrue(IsAReverbZone());

		LogOutput("Room Toggle: ", true);
	}

	private IEnumerator ToggleParamTest(RoomParameters parameter, Func<bool> getModifiedParameter, bool initialParameterValue)
	{
		_manager.ToggleParam(parameter);
		yield return null;
		Assert.AreEqual(!initialParameterValue, getModifiedParameter());

		_manager.ToggleParam(parameter);
		yield return null;
		Assert.AreEqual(initialParameterValue, getModifiedParameter());

		LogOutput($"Toggle {parameter}: ", true);
	}

	private void RandomizeAndResetTest(RoomParameters[] in_params, RoomParametersValues in_initialValues)
	{
		_manager.RandomizeParams(in_params);
		_manager.ResetParams();

		foreach (RoomParameters parameter in in_params)
		{
			switch (parameter)
			{
				case RoomParameters.RoomEnabled:
					Assert.AreEqual(in_initialValues.RoomEnabled, _akRoom.enabled);
					break;

				case RoomParameters.RoomTone:
					Assert.AreEqual(in_initialValues.RoomToneEnabled, _manager.CurrentRoomToneEnabled);
					break;

				case RoomParameters.ParentRoom:
					Assert.AreEqual(in_initialValues.ParentRoomEnabled, IsParentRoomEnabled());
					break;

				case RoomParameters.ReverbAuxBus:
					Assert.AreEqual(_manager.AuxBusses[in_initialValues.AuxBusIndex], _akRoom.reverbAuxBus);
					break;

				case RoomParameters.AuxSendLevel:
					Assert.AreEqual(in_initialValues.AuxSendLevel, _akRoom.roomToneAuxSend);
					break;

				case RoomParameters.ReverbLevel:
					Assert.AreEqual(in_initialValues.ReverbLevel, _akRoom.reverbLevel);
					break;

				case RoomParameters.TransmissionLoss:
					Assert.AreEqual(in_initialValues.TransmissionLoss, _akRoom.transmissionLoss);
					break;

				case RoomParameters.ReverbZone:
					Assert.AreEqual(in_initialValues.ReverbZoneEnabled, _akRoom.enableReverbZone);
					break;

				case RoomParameters.TransitionRegionWidth:
					Assert.AreEqual(in_initialValues.TransitionRegionWidth, _akRoom.transitionRegionWidth);
					break;

				default:
					Assert.Fail("Room Parameter not found.");
					break;
			}
		}
	}
}
