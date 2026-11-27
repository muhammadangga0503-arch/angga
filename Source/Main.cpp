#include <juce_gui_extra/juce_gui_extra.h>

#if OMH_WEBVIEW
 #include "ui/WebViewComponent.h"
 using MainUI = WebViewComponent;
#else
 #include "ui/NativeComponent.h"
 using MainUI = NativeComponent;
#endif

/**
    JUCE application entry point. The UI class is chosen at build time:
      - default           -> NativeComponent  (lightweight, good for 2 GB RAM)
      - -DOMH_WEBVIEW=ON   -> WebViewComponent (HTML UI via WebView2)
    Both share the identical AudioHost / AudioProcessorGraph backend.
*/
class OneMixHeritageApplication : public juce::JUCEApplication
{
public:
    OneMixHeritageApplication() = default;

    const juce::String getApplicationName() override    { return "ONE MIX HERITAGE V3 Engine"; }
    const juce::String getApplicationVersion() override { return "3.0.0"; }
    bool moreThanOneInstanceAllowed() override          { return true; }

    void initialise (const juce::String&) override { mainWindow.reset (new MainWindow (getApplicationName())); }
    void shutdown() override                       { mainWindow = nullptr; }
    void systemRequestedQuit() override            { quit(); }

    class MainWindow : public juce::DocumentWindow
    {
    public:
        explicit MainWindow (juce::String name)
            : DocumentWindow (name, juce::Colours::black, DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (new MainUI(), true);
            setResizable (true, true);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }

        void closeButtonPressed() override { JUCEApplication::getInstance()->systemRequestedQuit(); }

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainWindow)
    };

private:
    std::unique_ptr<MainWindow> mainWindow;
};

START_JUCE_APPLICATION (OneMixHeritageApplication)
