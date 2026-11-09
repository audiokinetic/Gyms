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
using System;
using UnityEngine;

public class AcousticsGymTests : GymTests
{
	protected const float Tolerance = 0.001f;

	protected void TestFloatVariation(Func<float> getValue, float variation, Action variationAction, int nbIterations, float min, float max, float tolerance = Tolerance)
	{
		Assert.AreNotEqual(0f, variation, "Variation can't be zero.");

		float initialValue = getValue();
		for (int i = 1; i <= nbIterations; ++i)
		{
			variationAction.Invoke();
			float expected = Mathf.Clamp(initialValue + variation * i, min, max);
			Assert.AreEqual(expected, getValue(), tolerance);
		}
	}

	protected void TestFloatVariation(Func<float> getValue, float newValue, float variation, Action variationAction, float min, float max, float tolerance = Tolerance)
	{
		Assert.AreNotEqual(0f, variation, "Variation can't be zero.");

		float initialValue = getValue();
		float nbIterations = Mathf.CeilToInt(Mathf.Abs(getValue() - newValue) / Mathf.Abs(variation));
		for (int i = 1; i <= nbIterations; ++i)
		{
			variationAction.Invoke();
			float expected = Mathf.Clamp(initialValue + variation * i, min, max);
			Assert.AreEqual(expected, getValue(), tolerance);
		}
	}

	protected void TestClampMax(Func<float> getValue, float variationInc, Action incrementAction, float max, float tolerance = Tolerance)
	{
		Assert.IsTrue(variationInc > 0f, $"Variation must be greater than zero, but was {variationInc}");

		// Test increment to max
		TestFloatVariation(getValue, max, variationInc, incrementAction, float.MinValue, max, tolerance);

		// Test clamp to max
		incrementAction.Invoke();
		Assert.AreEqual(max, getValue());
	}

	protected void TestClampMin(Func<float> getValue, float variationDec, Action decrementAction, float min, float tolerance = Tolerance)
	{
		Assert.IsTrue(variationDec < 0f, $"Variation must be less than zero, but was {variationDec}");

		// Test decrement to min
		TestFloatVariation(getValue, min, variationDec, decrementAction, min, float.MaxValue, tolerance);

		// Test clamp to min
		decrementAction.Invoke();
		Assert.AreEqual(min, getValue());
	}

	protected void TestAllFloatVariations(Func<float> getValue, float variationInc, float variationDec, Action incrementAction, Action decrementAction, float min, float max, float tolerance = Tolerance)
	{
		Assert.IsTrue(variationInc > 0f, $"VariationInc must be greater than zero, but was {variationInc}");
		Assert.IsTrue(variationDec < 0f, $"VariationDec must be less than zero, but was {variationDec}");

		int nbIterations = 2;

		// Test increment
		RunStep(() => TestFloatVariation(getValue,
				variationInc, incrementAction.Invoke, nbIterations,
				float.MinValue, float.MaxValue, tolerance),
				"The increment test failed.");
		Debug.Log($"\tIncrement {nbIterations} times: true");

		// Test decrement
		RunStep(() => TestFloatVariation(getValue,
				variationDec, decrementAction.Invoke, nbIterations,
				float.MinValue, float.MaxValue, tolerance),
				"The decrement test failed.");
		Debug.Log($"\tDecrement {nbIterations} times: true");


		// Test clamp max
		if (max != float.MaxValue)
		{
			RunStep(() => TestClampMax(getValue, variationInc, incrementAction, max, tolerance),
				"The clamp to max test failed.");
			Debug.Log("\tClamp to max: true");
		}

		// Test clamp min
		if (min != float.MinValue)
		{
			RunStep(() => TestClampMin(getValue, variationDec, decrementAction, min, tolerance),
				"The clamp to min test failed.");
			Debug.Log("\tClamp to min: true");
		}
	}

	private static void RunStep(Action step, string failureMessage)
	{
		try { step(); }
		catch (AssertionException ex)
		{
			throw new AssertionException($"{failureMessage}\n{ex.Message}", ex);
		}
	}
}
