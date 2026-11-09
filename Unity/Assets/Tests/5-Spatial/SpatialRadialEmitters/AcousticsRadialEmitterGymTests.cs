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

using UnityEngine;

public class AcousticsRadialEmitterGymTests : AcousticsGymTests
{
	protected void InnerOuterRadiusVariationTests()
	{
		AkRadialEmitter akRadialEmitter = GameObject.Find("SpatialEmitter").GetComponent<AkRadialEmitter>();

		SpatialRadialEmitterParams_Interact increaseInnerRadiusButton = GameObject.Find("InnerRadius+").GetComponent<SpatialRadialEmitterParams_Interact>();
		SpatialRadialEmitterParams_Interact decreaseInnerRadiusButton = GameObject.Find("InnerRadius-").GetComponent<SpatialRadialEmitterParams_Interact>();
		SpatialRadialEmitterParams_Interact increaseOuterRadiusButton = GameObject.Find("OuterRadius+").GetComponent<SpatialRadialEmitterParams_Interact>();
		SpatialRadialEmitterParams_Interact decreaseOuterRadiusButton = GameObject.Find("OuterRadius-").GetComponent<SpatialRadialEmitterParams_Interact>();

		float initialInnerRadius = akRadialEmitter.innerRadius;
		float initialOuterRadius = akRadialEmitter.outerRadius;

		float minInnerRadius = 0f;
		float maxInnerRadius = initialOuterRadius;
		Debug.Log("Inner radius all variation tests (max clamp = outer radius): ");
		TestAllFloatVariations(() => akRadialEmitter.innerRadius,
			increaseInnerRadiusButton.Variation, decreaseInnerRadiusButton.Variation,
			increaseInnerRadiusButton.OnInteract, decreaseInnerRadiusButton.OnInteract,
			minInnerRadius, maxInnerRadius);

		akRadialEmitter.innerRadius = initialInnerRadius; // Reset inner radius to initial

		float minOuterRadius = initialInnerRadius;
		float maxOuterRadius = float.MaxValue;
		Debug.Log("Outer radius all variation tests (min clamp = inner radius): ");
		TestAllFloatVariations(() => akRadialEmitter.outerRadius,
			increaseOuterRadiusButton.Variation, decreaseOuterRadiusButton.Variation,
			increaseOuterRadiusButton.OnInteract, decreaseOuterRadiusButton.OnInteract,
			minOuterRadius, maxOuterRadius);
	}
}
