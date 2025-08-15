#pragma warning(push)
#pragma warning(disable : 4996)
#include <sphelper.h>
#pragma warning(pop)

#include "VI_UI.h"
#include <windows.h>
#include <iostream>
#include <sapi.h>
#include <atlbase.h> // For CComPtr

using namespace std;

string VI_UI::listen() {
    cout << "[DEBUG] Initializing COM..." << endl;
    HRESULT hr = ::CoInitialize(NULL);
    if (FAILED(hr)) {
        cout << "[ERROR] Failed to initialize COM library." << endl;
        return "";
    }

    CComPtr<ISpRecognizer> cpRecognizer;
    CComPtr<ISpRecoContext> cpRecoContext;
    CComPtr<ISpRecoGrammar> cpGrammar;
    CComPtr<ISpRecoResult> cpResult;

    // Create recognizer
    cout << "[DEBUG] Creating recognizer..." << endl;
    hr = cpRecognizer.CoCreateInstance(CLSID_SpInprocRecognizer);
    if (FAILED(hr)) {
        cout << "[ERROR] Failed to create recognizer." << endl;
        CoUninitialize();
        return "";
    }

    // Explicitly set default audio input (microphone)
    cout << "[DEBUG] Binding to default microphone..." << endl;
    CComPtr<ISpAudio> cpAudio;
    hr = SpCreateDefaultObjectFromCategoryId(SPCAT_AUDIOIN, &cpAudio);
    if (SUCCEEDED(hr)) {
        hr = cpRecognizer->SetInput(cpAudio, TRUE);
    }
    if (FAILED(hr)) {
        cout << "[ERROR] Failed to set microphone input." << endl;
        CoUninitialize();
        return "";
    }

    // Create recognition context
    hr = cpRecognizer->CreateRecoContext(&cpRecoContext);
    if (FAILED(hr)) {
        cout << "[ERROR] Failed to create recognition context." << endl;
        CoUninitialize();
        return "";
    }

    // Set event notifications
    hr = cpRecoContext->SetNotifyWin32Event();
    if (FAILED(hr)) {
        cout << "[ERROR] Failed to set notification event." << endl;
        CoUninitialize();
        return "";
    }

    const ULONGLONG interest = SPFEI(SPEI_RECOGNITION);
    cpRecoContext->SetInterest(interest, interest);

    // Load dictation grammar
    hr = cpRecoContext->CreateGrammar(1, &cpGrammar);
    if (FAILED(hr)) {
        cout << "[ERROR] Failed to create grammar." << endl;
        CoUninitialize();
        return "";
    }

    hr = cpGrammar->LoadDictation(NULL, SPLO_STATIC);
    if (FAILED(hr)) {
        cout << "[ERROR] Failed to load dictation grammar." << endl;
        CoUninitialize();
        return "";
    }

    cpGrammar->SetDictationState(SPRS_ACTIVE);

    cout << "[Listening... Please speak your destination ID]" << endl;

    // Wait up to 30 seconds
    HANDLE hEvent = cpRecoContext->GetNotifyEventHandle();
    DWORD wait = WaitForSingleObject(hEvent, 30000);

    string recognizedText = "";

    if (wait == WAIT_OBJECT_0) {
        CSpEvent event;
        while (event.GetFrom(cpRecoContext) == S_OK) {
            if (event.eEventId == SPEI_RECOGNITION) {
                cpResult = event.RecoResult();
                WCHAR* pwszText = nullptr;
                hr = cpResult->GetText(SP_GETWHOLEPHRASE, SP_GETWHOLEPHRASE, TRUE, &pwszText, NULL);
                if (SUCCEEDED(hr) && pwszText) {
                    wstring wtext(pwszText);
                    recognizedText = string(wtext.begin(), wtext.end());
                    CoTaskMemFree(pwszText);
                    cout << "[Recognized] " << recognizedText << endl;
                }
                break;
            }
        }
    }
    else {
        cout << "[Timeout] No speech detected within 30 seconds." << endl;
    }

    cpGrammar->SetDictationState(SPRS_INACTIVE);
    CoUninitialize();
    return recognizedText;
}

void VI_UI::speak(const string& text) {
    ISpVoice* pVoice = NULL;
    if (FAILED(::CoInitialize(NULL))) return;

    HRESULT hr = CoCreateInstance(CLSID_SpVoice, NULL, CLSCTX_ALL, IID_ISpVoice, (void**)&pVoice);
    if (SUCCEEDED(hr)) {
        wstring wtext(text.begin(), text.end());
        pVoice->Speak(wtext.c_str(), SPF_ASYNC, NULL);
        pVoice->WaitUntilDone(10000);
        pVoice->Release();
    }
    CoUninitialize();
}

void VI_UI::prompt(const string& text) {
    cout << "[Instruction]: " << text << endl;
    speak(text);
}
