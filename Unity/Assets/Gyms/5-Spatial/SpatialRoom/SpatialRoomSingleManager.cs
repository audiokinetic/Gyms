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
using System;
using System.Collections.ObjectModel;
using UnityEngine;
using UnityEngine.UI;
using Random = UnityEngine.Random;

public class SpatialRoomSingleManager : MonoBehaviour
{
	public enum RoomParameters
	{
		RoomEnabled,
		TransmissionLoss,
		ReverbAuxBus,
		ReverbLevel,
		RoomTone,
		AuxSendLevel,
		ReverbZone,
		ParentRoom,
		TransitionRegionWidth,
	}

	public struct RoomParametersValues
	{
		public bool RoomEnabled;
		public float TransmissionLoss;
		public int AuxBusIndex;
		public float ReverbLevel;
		public bool RoomToneEnabled;
		public float AuxSendLevel;
		public bool ReverbZoneEnabled;
		public bool ParentRoomEnabled;
		public float TransitionRegionWidth;
	}

	// Singleton.
	private static SpatialRoomSingleManager m_instance;
	public static SpatialRoomSingleManager Instance
	{
		get
		{
			return m_instance;
		}
	}

	[SerializeField] protected Text _RoomEnabledValueText;
	[SerializeField] protected Text _TransmissionLossText;
	[SerializeField] protected Text _TransmissionLossValueText;
	[SerializeField] protected Text _ReverbAuxBusText;
	[SerializeField] protected Text _ReverbAuxBusValueText;
	[SerializeField] protected Text _ReverbLevelText;
	[SerializeField] protected Text _ReverbLevelValueText;
	[SerializeField] protected Text _RoomToneEnabledText;
	[SerializeField] protected Text _RoomToneEnabledValueText;
	[SerializeField] protected Text _AuxSendLevelText;
	[SerializeField] protected Text _AuxSendLevelValueText;
	[SerializeField] protected Text _ReverbZoneEnabledText;
	[SerializeField] protected Text _ReverbZoneEnabledValueText;
	[SerializeField] protected Text _ParentRoomText;
	[SerializeField] protected Text _ParentRoomValueText;
	[SerializeField] protected Text _TransitionRegionWidthText;
	[SerializeField] protected Text _TransitionRegionWidthValueText;

	[SerializeField] protected AK.Wwise.AuxBus[] auxBusses;
	[SerializeField] protected Color[] auxBusColors;

	[SerializeField] protected AkRoom roomComponent;
	[SerializeField] protected MeshRenderer roomVisualMaterial;
	[SerializeField] protected AkRoom parentRoomComponent;
	[SerializeField] protected AkReverbZone reverbZoneComponent;

	[SerializeField] protected float maxTransitionRegionWidth;

	private RoomParametersValues defaultParameters;
	private RoomParametersValues currentParameters;

	public bool CurrentRoomEnabled
	{
		get
		{
			return currentParameters.RoomEnabled;
		}
	}

	public bool CurrentParentRoomEnabled
	{
		get
		{
			return currentParameters.ParentRoomEnabled;
		}
	}
	public bool CurrentReverbZoneEnabled
	{
		get
		{
			return currentParameters.ReverbZoneEnabled;
		}
	}
	public bool CurrentRoomToneEnabled
	{
		get
		{
			return currentParameters.RoomToneEnabled;
		}
	}
	public string CurrentAuxBus
	{
		get
		{
			return auxBusses[currentParameters.AuxBusIndex].ToString();
		}
	}

	public ReadOnlyCollection<AuxBus> AuxBusses
	{
		get
		{
			return Array.AsReadOnly(auxBusses);
		}
	}

	public Color CurrentAuxBusColor
	{
		get
		{
			return auxBusColors[currentParameters.AuxBusIndex];
		}
	}

	private bool RoomTonePosted = false;

	private Color _disabledColor = new Color(0.5f, 0.5f, 0.5f, 1f);
	private Color _enabledColor = new Color(1f, 1f, 1f, 1f);

	private void InitializeParams()
	{
		if (roomComponent != null)
		{
			defaultParameters.RoomEnabled = roomComponent.enabled;
			defaultParameters.TransmissionLoss = roomComponent.transmissionLoss;
			defaultParameters.AuxBusIndex = 0;
			for (int i = 0; i < auxBusses.Length; i++)
			{
				if (roomComponent.reverbAuxBus.Id == auxBusses[i].Id)
				{
					defaultParameters.AuxBusIndex = i;
					break;
				}
			}
			defaultParameters.ReverbLevel = roomComponent.reverbLevel;
			defaultParameters.RoomToneEnabled = roomComponent.roomToneEvent.IsValid();
			defaultParameters.AuxSendLevel = roomComponent.roomToneAuxSend;

			if (reverbZoneComponent != null)
			{
				defaultParameters.ReverbZoneEnabled = reverbZoneComponent.ReverbZone.GetID() == roomComponent.GetID();
				defaultParameters.ParentRoomEnabled = reverbZoneComponent.ParentRoom.GetID() != AkRoom.INVALID_ROOM_ID;
				defaultParameters.TransitionRegionWidth = reverbZoneComponent.TransitionRegionWidth;
			}
		}
	}

	private void Awake()
	{
		// Singleton instantiation.
		if (m_instance)
		{
			DestroyImmediate(this);
			return;
		}

		m_instance = this;

		InitializeParams();
	}

	private void OnDestroy()
	{
		if (m_instance)
		{
			m_instance = null;
		}
	}

	void Start()
	{
		ResetParams();
	}

	public void ResetParams()
	{
		currentParameters = defaultParameters;

		UpdateComponents();
		UpdateUI();
	}

	public void RandomizeParams(RoomParameters[] in_params)
	{
		foreach (var param in in_params)
		{
			switch (param)
			{
				case RoomParameters.RoomEnabled:
					currentParameters.RoomEnabled = Random.value < 0.5f;
					break;
				case RoomParameters.TransmissionLoss:
					currentParameters.TransmissionLoss = Mathf.Floor(Random.value * 10f) / 10f;
					break;
				case RoomParameters.ReverbAuxBus:
					currentParameters.AuxBusIndex = Random.Range(0, auxBusses.Length);
					break;
				case RoomParameters.ReverbLevel:
					currentParameters.ReverbLevel = Mathf.Floor(Random.value * 10f) / 10f;
					break;
				case RoomParameters.RoomTone:
					currentParameters.RoomToneEnabled = Random.value < 0.5f;
					break;
				case RoomParameters.AuxSendLevel:
					currentParameters.AuxSendLevel = Mathf.Floor(Random.value * 10f) / 10f;
					break;
				case RoomParameters.ReverbZone:
					currentParameters.ReverbZoneEnabled = Random.value < 0.5f;
					break;
				case RoomParameters.ParentRoom:
					currentParameters.ParentRoomEnabled = Random.value < 0.5f;
					break;
				case RoomParameters.TransitionRegionWidth:
					currentParameters.TransitionRegionWidth = (Mathf.Floor(Random.value * 10f) / 10f) * Random.Range(0, maxTransitionRegionWidth);
					break;
			}
		}

		UpdateComponents();
		UpdateUI();
	}

	public void ToggleParam(RoomParameters in_param)
	{
		switch (in_param)
		{
			case RoomParameters.RoomEnabled:
				currentParameters.RoomEnabled = !currentParameters.RoomEnabled;
				break;
			case RoomParameters.RoomTone:
				currentParameters.RoomToneEnabled = !currentParameters.RoomToneEnabled;
				break;
			case RoomParameters.ReverbZone:
				currentParameters.ReverbZoneEnabled = !currentParameters.ReverbZoneEnabled;
				break;
			case RoomParameters.ParentRoom:
				currentParameters.ParentRoomEnabled = !currentParameters.ParentRoomEnabled;
				break;
		}

		UpdateComponents();
		UpdateUI();
	}

	public void ChangeAuxBus()
	{
		currentParameters.AuxBusIndex++;
		currentParameters.AuxBusIndex %= auxBusses.Length;

		UpdateComponents();
		UpdateUI();
	}

	public void IncreaseFloatValue(RoomParameters in_param, float in_variation)
	{
		switch (in_param)
		{
			case RoomParameters.TransmissionLoss:
				currentParameters.TransmissionLoss += in_variation;
				currentParameters.TransmissionLoss = Mathf.Clamp(currentParameters.TransmissionLoss, 0f, 1f);
				break;
			case RoomParameters.ReverbLevel:
				currentParameters.ReverbLevel += in_variation;
				currentParameters.ReverbLevel = Mathf.Clamp(currentParameters.ReverbLevel, 0f, 1f);
				break;
			case RoomParameters.AuxSendLevel:
				currentParameters.AuxSendLevel += in_variation;
				currentParameters.AuxSendLevel = Mathf.Clamp(currentParameters.AuxSendLevel, 0f, 1f);
				break;
			case RoomParameters.TransitionRegionWidth:
				currentParameters.TransitionRegionWidth += in_variation;
				currentParameters.TransitionRegionWidth = Mathf.Clamp(currentParameters.TransitionRegionWidth, 0f, maxTransitionRegionWidth);
				break;
		}

		UpdateComponents();
		UpdateUI();
	}

	public void UpdateComponents()
	{
		roomComponent.enabled = currentParameters.RoomEnabled;
		if (!currentParameters.RoomEnabled)
		{
			// disabling the room will stop all sounds posted on the room
			RoomTonePosted = false;
			currentParameters.RoomToneEnabled = false;
			currentParameters.ReverbZoneEnabled = false;
		}

		roomComponent.transmissionLoss = currentParameters.TransmissionLoss;
		roomComponent.reverbAuxBus = auxBusses[currentParameters.AuxBusIndex];
		roomComponent.reverbLevel = currentParameters.ReverbLevel;
		roomComponent.roomToneAuxSend = currentParameters.AuxSendLevel;

		if (currentParameters.RoomEnabled)
		{
			// post/stop room tone
			if (currentParameters.RoomToneEnabled && !RoomTonePosted)
			{
				roomComponent.PostRoomTone();
				RoomTonePosted = true;
			}
			else if (!currentParameters.RoomToneEnabled && RoomTonePosted)
			{
				if (roomComponent.roomToneEvent.IsValid())
				{
					AkUnitySoundEngine.StopAll(roomComponent.GetID());
					RoomTonePosted = false;
				}
			}
		}

		if (reverbZoneComponent == null)
			return;

		reverbZoneComponent.enabled = currentParameters.ReverbZoneEnabled;

		var parentRoom = currentParameters.ParentRoomEnabled ? parentRoomComponent : null;
		parentRoomComponent.enabled = currentParameters.ParentRoomEnabled;
		var parentRoomMeshRenderer = parentRoomComponent.gameObject.GetComponent<MeshRenderer>();
		if (parentRoomMeshRenderer)
		{
			parentRoomMeshRenderer.enabled = currentParameters.ParentRoomEnabled;
		}

		if (reverbZoneComponent.ParentRoom != parentRoom || reverbZoneComponent.TransitionRegionWidth != currentParameters.TransitionRegionWidth)
		{
			reverbZoneComponent.ParentRoom = parentRoom;
			reverbZoneComponent.TransitionRegionWidth = currentParameters.TransitionRegionWidth;
			if (currentParameters.ReverbZoneEnabled)
				reverbZoneComponent.SetReverbZone();
		}
	}

	public void UpdateUI()
	{
		var currentAuxBus = auxBusses[currentParameters.AuxBusIndex];
		var currentAuxBusColor = auxBusColors[currentParameters.AuxBusIndex];

		// Panel Values
		_RoomEnabledValueText.text = currentParameters.RoomEnabled ? "Enabled" : "Disabled";
		_TransmissionLossValueText.text = string.Format("{0:0.00}", currentParameters.TransmissionLoss);
		_ReverbAuxBusValueText.text = currentAuxBus.IsValid() ? currentAuxBus.ToString() : "None";
		_ReverbLevelValueText.text = string.Format("{0:0.00}", currentParameters.ReverbLevel);
		_RoomToneEnabledValueText.text = currentParameters.RoomToneEnabled ? "Playing" : "Stopped";
		_AuxSendLevelValueText.text = string.Format("{0:0.00}", currentParameters.AuxSendLevel);
		_ReverbZoneEnabledValueText.text = currentParameters.ReverbZoneEnabled ? "Enabled" : "Disabled";
		_ParentRoomValueText.text = currentParameters.ParentRoomEnabled ? parentRoomComponent.name : "Outdoors";
		_TransitionRegionWidthValueText.text = string.Format("{0:0.00}", currentParameters.TransitionRegionWidth);

		// Panel text color
		_ReverbAuxBusValueText.color = new Color(currentAuxBusColor.r, currentAuxBusColor.g, currentAuxBusColor.b, 1f);

		if (currentParameters.RoomEnabled)
		{
			_TransmissionLossText.color = _enabledColor;
			_TransmissionLossValueText.color = _enabledColor;
			_ReverbAuxBusText.color = _enabledColor;
			_ReverbLevelText.color = _enabledColor;
			_ReverbLevelValueText.color = _enabledColor;
			_RoomToneEnabledText.color = _enabledColor;
			_RoomToneEnabledValueText.color = _enabledColor;
			_AuxSendLevelText.color = _enabledColor;
			_AuxSendLevelValueText.color = _enabledColor;
			_ReverbZoneEnabledText.color = _enabledColor;
			_ReverbZoneEnabledValueText.color = _enabledColor;

			if (currentParameters.ReverbZoneEnabled)
			{
				_ParentRoomText.color = _enabledColor;
				_ParentRoomValueText.color = _enabledColor;
				_TransitionRegionWidthText.color = _enabledColor;
				_TransitionRegionWidthValueText.color = _enabledColor;
			}
			else
			{
				_ParentRoomText.color = _disabledColor;
				_ParentRoomValueText.color = _disabledColor;
				_TransitionRegionWidthText.color = _disabledColor;
				_TransitionRegionWidthValueText.color = _disabledColor;
			}
		}
		else
		{
			_TransmissionLossText.color = _disabledColor;
			_TransmissionLossValueText.color = _disabledColor;
			_ReverbAuxBusText.color = _disabledColor;
			_ReverbLevelText.color = _disabledColor;
			_ReverbLevelValueText.color = _disabledColor;
			_RoomToneEnabledText.color = _disabledColor;
			_RoomToneEnabledValueText.color = _disabledColor;
			_AuxSendLevelText.color = _disabledColor;
			_AuxSendLevelValueText.color = _disabledColor;
			_ReverbZoneEnabledText.color = _disabledColor;
			_ReverbZoneEnabledValueText.color = _disabledColor;
			_ParentRoomText.color = _disabledColor;
			_ParentRoomValueText.color = _disabledColor;
			_TransitionRegionWidthText.color = _disabledColor;
			_TransitionRegionWidthValueText.color = _disabledColor;
		}

		// Visual mesh material colors
		UnityEngine.Color color = auxBusColors[currentParameters.AuxBusIndex];
		var alpha = 0f;
		if (currentParameters.RoomEnabled)
		{
			alpha = currentParameters.TransmissionLoss;
		}
		roomVisualMaterial.material.color = new UnityEngine.Color(color.r, color.g, color.b, alpha);
	}
}