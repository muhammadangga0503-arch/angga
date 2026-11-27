#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include <optional>
#include "AudioHost.h"

/**
    WebViewComponent — the WebView2 (HTML) UI, same as ONE_MIX_PRO.exe.
    Heavier (Chromium ≈ 300–450 MB). Built only when CMake option OMH_WEBVIEW=ON.
    Shares the exact AudioHost / AudioProcessorGraph backend with the native UI.
*/
class WebViewComponent : public juce::Component,
                         private juce::Timer
{
public:
    WebViewComponent();
    ~WebViewComponent() override;

    void resized() override;

private:
    void timerCallback() override;

    juce::WebBrowserComponent::Options makeOptions();
    std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url);

    AudioHost host;
    juce::WebBrowserComponent webView { makeOptions() };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WebViewComponent)
};
