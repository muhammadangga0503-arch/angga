#include "WebViewComponent.h"
#include "BinaryData.h"
#include <cstring>

namespace
{
    juce::String mimeForExtension (const juce::String& path)
    {
        if (path.endsWithIgnoreCase (".html")) return "text/html";
        if (path.endsWithIgnoreCase (".js"))   return "text/javascript";
        if (path.endsWithIgnoreCase (".mjs"))  return "text/javascript";
        if (path.endsWithIgnoreCase (".css"))  return "text/css";
        if (path.endsWithIgnoreCase (".svg"))  return "image/svg+xml";
        if (path.endsWithIgnoreCase (".png"))  return "image/png";
        if (path.endsWithIgnoreCase (".json")) return "application/json";
        if (path.endsWithIgnoreCase (".woff2"))return "font/woff2";
        return "application/octet-stream";
    }
}

WebViewComponent::WebViewComponent()
{
    setSize (1280, 760);
    addAndMakeVisible (webView);
    webView.goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
    startTimerHz (30);
}

WebViewComponent::~WebViewComponent() = default;

juce::WebBrowserComponent::Options WebViewComponent::makeOptions()
{
    using WB = juce::WebBrowserComponent;

    return WB::Options{}
        .withBackend (WB::Options::Backend::webview2)
        .withWinWebView2Options (
            WB::Options::WinWebView2{}
                .withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory)))
        .withNativeIntegrationEnabled()
        .withResourceProvider (
            [this] (const auto& url) { return getResource (url); },
            juce::URL { "http://localhost/" }.getOrigin())

        .withNativeFunction (juce::Identifier ("setMasterFader"),
            [this] (const juce::Array<juce::var>& a, auto complete)
            { if (a.size() > 0) host.engine().setMasterFader ((float) a[0]); complete (juce::var()); })

        .withNativeFunction (juce::Identifier ("setChannelFader"),
            [this] (const juce::Array<juce::var>& a, auto complete)
            { if (a.size() > 1) host.engine().setChannelFader ((int) a[0], (float) a[1]); complete (juce::var()); })

        .withNativeFunction (juce::Identifier ("setChannelMute"),
            [this] (const juce::Array<juce::var>& a, auto complete)
            { if (a.size() > 1) host.engine().setChannelMute ((int) a[0], (bool) a[1]); complete (juce::var()); })

        .withNativeFunction (juce::Identifier ("setChannelSolo"),
            [this] (const juce::Array<juce::var>& a, auto complete)
            { if (a.size() > 1) host.engine().setChannelSolo ((int) a[0], (bool) a[1]); complete (juce::var()); })

        .withNativeFunction (juce::Identifier ("setChannelEq"),
            [this] (const juce::Array<juce::var>& a, auto complete)
            { if (a.size() > 2) host.engine().setChannelEq ((int) a[0], (int) a[1], (float) a[2]); complete (juce::var()); })

        .withNativeFunction (juce::Identifier ("openAudioSettings"),
            [this] (const juce::Array<juce::var>&, auto complete)
            { host.showAudioSettings(); complete (juce::var()); });
}

std::optional<juce::WebBrowserComponent::Resource>
WebViewComponent::getResource (const juce::String& url)
{
    juce::String path = url;
    if (path.startsWith ("/")) path = path.substring (1);
    if (path.isEmpty())        path = "index.html";

    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        const juce::String original { BinaryData::originalFilenames[i] };
        if (original == path || path.endsWith (original))
        {
            int size = 0;
            if (const char* data = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size))
            {
                std::vector<std::byte> bytes ((size_t) size);
                std::memcpy (bytes.data(), data, (size_t) size);
                return juce::WebBrowserComponent::Resource { std::move (bytes),
                                                             mimeForExtension (original) };
            }
        }
    }
    return std::nullopt;
}

void WebViewComponent::timerCallback()
{
    juce::DynamicObject::Ptr payload = new juce::DynamicObject();

    juce::Array<juce::var> masters;
    {
        juce::DynamicObject::Ptr m0 = new juce::DynamicObject();
        m0->setProperty ("l", host.engine().getMasterMeterL());
        m0->setProperty ("r", host.engine().getMasterMeterR());
        masters.add (juce::var (m0.get()));
    }
    payload->setProperty ("masters", masters);

    juce::Array<juce::var> chans;
    for (int c = 0; c < GraphEngine::kNumCh; ++c)
        chans.add (host.engine().getChannelMeter (c));
    payload->setProperty ("channels", chans);

    webView.emitEventIfBrowserIsVisible ("meters", juce::var (payload.get()));
}

void WebViewComponent::resized()
{
    webView.setBounds (getLocalBounds());
}
