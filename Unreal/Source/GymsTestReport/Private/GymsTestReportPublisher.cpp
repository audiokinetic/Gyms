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

#include "GymsTestReportPublisher.h"

#include "GymsJUnitReport.h"
#include "GymsTestReportLog.h"
#include "GymsTestReportSettings.h"
#include "GymsTestReportTypes.h"
#include "Dom/JsonObject.h"
#include "HAL/PlatformProcess.h"
#include "HttpManager.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonSerializer.h"

namespace GymsTestReportPublisher
{
	const float SendTimeoutSeconds = 60.f;

	void OnHttpResponseReceived(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful)
	{
		if (bWasSuccessful && Response.IsValid())
		{
			int32 ResponseCode = Response->GetResponseCode();
			if (EHttpResponseCodes::IsOk(ResponseCode))
			{
				UE_LOG(LogGymsTestReport, Log, TEXT("Test report sent successfully (HTTP %d)"), ResponseCode);
			}
			else
			{
				UE_LOG(LogGymsTestReport, Warning, TEXT("Server returned HTTP %d when sending test report"), ResponseCode);
			}
		}
		else
		{
			UE_LOG(LogGymsTestReport, Error, TEXT("Failed to send test report to server"));
		}
	}

	void SendReport(const FString& Report, const FString& URL, const FString& Platform, const FString& BuildConfig)
	{
		UE_LOG(LogGymsTestReport, Log, TEXT("Sending test report to: %s (platform %s, build config %s)"), *URL, *Platform, *BuildConfig);

		TSharedPtr<FJsonObject> RoboQAHeader = MakeShareable(new FJsonObject);
		RoboQAHeader->SetStringField(TEXT("roboqa::platform"), Platform);
		RoboQAHeader->SetStringField(TEXT("roboqa::buildcfg"), BuildConfig);
		RoboQAHeader->SetStringField(TEXT("roboqa::channelcfg"), TEXT("def"));
		RoboQAHeader->SetStringField(TEXT("roboqa::importname"), TEXT("Gyms [Import]"));
		RoboQAHeader->SetStringField(TEXT("roboqa::importpackage"), TEXT("WwiseTests"));

		FString RoboQAHeaderString;
		TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&RoboQAHeaderString);
		FJsonSerializer::Serialize(RoboQAHeader.ToSharedRef(), Writer);

		TSharedRef<IHttpRequest> HttpRequest = FHttpModule::Get().CreateRequest();
		HttpRequest->SetURL(URL);
		HttpRequest->SetVerb(TEXT("POST"));
		HttpRequest->SetHeader(TEXT("Content-Type"), TEXT("text/xml"));
		HttpRequest->SetHeader(TEXT("X-RoboQA-Params"), RoboQAHeaderString);
		HttpRequest->SetContentAsString(Report);
		HttpRequest->SetTimeout(SendTimeoutSeconds);
		HttpRequest->OnProcessRequestComplete().BindStatic(&OnHttpResponseReceived);
		HttpRequest->ProcessRequest();

		// Automation exits as soon as the test queue is empty: wait here so the report is sent first.
		// FullFlush has no time limit of its own; the request timeout bounds the wait.
		FHttpModule::Get().GetHttpManager().Flush(EHttpFlushReason::FullFlush);
	}

	void Publish(const TArray<TSharedPtr<IAutomationReport>>& Reports, const FGymsTestReportSettings& Settings)
	{
		const TArray<FGymsTestCaseResult> Results = GymsTestResults::CollectTestCaseResults(Reports);
		if (Results.Num() == 0)
		{
			UE_LOG(LogGymsTestReport, Warning, TEXT("No tests found to generate report"));
			return;
		}

		const FString ReportXml = GymsJUnitReport::Format(Results, FPlatformProcess::ComputerName(), FDateTime::UtcNow());

		if (!Settings.ReportPath.IsEmpty())
		{
			if (FFileHelper::SaveStringToFile(ReportXml, *Settings.ReportPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
			{
				FGymsTestRunSummary Summary;
				for (const FGymsTestCaseResult& Result : Results)
				{
					Summary.Add(Result);
				}
				UE_LOG(LogGymsTestReport, Log, TEXT("JUnit XML report generated successfully: %s"), *Settings.ReportPath);
				UE_LOG(LogGymsTestReport, Log, TEXT("Report Summary - Tests: %d, Failures: %d, Skipped: %d, Time: %.3fs"), Summary.Tests, Summary.Failures, Summary.Skipped, Summary.Time);
			}
			else
			{
				UE_LOG(LogGymsTestReport, Error, TEXT("Failed to save JUnit XML report to: %s"), *Settings.ReportPath);
			}
		}

		if (!Settings.ServerURL.IsEmpty())
		{
			SendReport(ReportXml, Settings.ServerURL, Settings.Platform, FGymsTestReportSettings::GetBuildConfig());
		}
	}
}
