#include <juce_audio_utils/juce_audio_utils.h>

class Editor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget,
               public juce::DragAndDropContainer
{
public:
    explicit Editor (juce::AudioProcessor& p) : AudioProcessorEditor (p) { setSize (460, 260); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff1e2227));
        g.setColour (juce::Colours::orange);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (12), 10, 2);
        g.setColour (juce::Colours::white);
        g.setFont (18.0f);
        g.drawFittedText (status, getLocalBounds().reduced (24), juce::Justification::centred, 6);
    }

    bool isInterestedInFileDrag (const juce::StringArray& f) override
    {
        return ! busy && juce::File (f[0]).hasFileExtension ("wav;mp3;flac;ogg;aif;aiff");
    }

    void filesDropped (const juce::StringArray& files, int, int) override
    {
        busy = true;
        midi = juce::File();
        show (juce::String::fromUTF8 (u8"Đang phân tích... (có thể mất một lúc)"));

        juce::File input (files[0]);
        auto engine = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                          .getSiblingFile ("engine.exe");
        auto out = juce::File::getSpecialLocation (juce::File::tempDirectory)
                       .getNonexistentChildFile (input.getFileNameWithoutExtension(), ".mid");
        juce::Component::SafePointer<Editor> safe (this);

        juce::Thread::launch ([safe, input, engine, out]
        {
            juce::ChildProcess proc;
            juce::String log;
            if (proc.start (juce::StringArray { engine.getFullPathName(), input.getFullPathName(),
                                                out.getFullPathName() },
                            juce::ChildProcess::wantStdOut))
                log = proc.readAllProcessOutput();

            juce::MessageManager::callAsync ([safe, out, log]
            {
                if (safe == nullptr) return;
                safe->busy = false;
                auto parts = juce::StringArray::fromTokens (
                    log.fromLastOccurrenceOf ("RESULT|", false, false).trim(), "|", "");
                if (out.existsAsFile() && parts.size() == 2)
                {
                    safe->midi = out;
                    safe->show ("BPM: " + parts[0] + "\nTone: " + parts[1]
                        + juce::String::fromUTF8 (u8"\n\nKéo từ đây vào Piano Roll"));
                }
                else
                    safe->show (juce::String::fromUTF8 (u8"Lỗi: không chuyển được. Kiểm tra engine.exe và file audio."));
            });
        });
    }

    void mouseDrag (const juce::MouseEvent&) override
    {
        if (midi.existsAsFile() && ! isDragAndDropActive())
            performExternalDragDropOfFiles ({ midi.getFullPathName() }, false, this);
    }

private:
    void show (const juce::String& s) { status = s; repaint(); }
    juce::String status { juce::String::fromUTF8 (u8"Thả file audio vào đây") };
    juce::File midi;
    bool busy = false;
};

class Processor : public juce::AudioProcessor
{
public:
    Processor() : AudioProcessor (BusesProperties()
                      .withInput ("In", juce::AudioChannelSet::stereo())
                      .withOutput ("Out", juce::AudioChannelSet::stereo())) {}
    const juce::String getName() const override { return "Audio2Piano"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    juce::AudioProcessorEditor* createEditor() override { return new Editor (*this); }
    bool hasEditor() const override { return true; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
