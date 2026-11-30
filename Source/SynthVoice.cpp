

#include "SynthVoice.h"


bool SynthVoice::canPlaySound (juce::SynthesiserSound* sound)
{
    return dynamic_cast<juce::SynthesiserSound*>(sound) != nullptr;
}

void SynthVoice::startNote (int midiNoteNumber, float velocity, juce::SynthesiserSound *sound, int currentPitchWheelPosition)
{
    adsr.reset();
    filterAdsr.reset();
    filter.reset();
    osc.setWaveFrequency(midiNoteNumber);
    adsr.noteOn();
    filterAdsr.noteOn();
}

void SynthVoice::stopNote (float velocity, bool allowTailOff)
{
    if (allowTailOff)
    {
        adsr.noteOff();
        filterAdsr.noteOff();

        if (!adsr.isActive())
            clearCurrentNote();
    }
    else 
    {
        adsr.reset();
        filterAdsr.reset();
        clearCurrentNote();
    }
    
}

void SynthVoice::controllerMoved (int controllerNumber, int newControllerValue)
{
    
}

void SynthVoice::pitchWheelMoved (int newPitchWheelValue)
{
    
}

void SynthVoice::prepareToPlay (double sampleRate, int samplesPerBlock, int outputChannels)
{
    juce::dsp::ProcessSpec spec;
    spec.maximumBlockSize = samplesPerBlock;
    spec.sampleRate = sampleRate;
    spec.numChannels = outputChannels;
    
    osc.prepareToPlay (spec);
    filterAdsr.setSampleRate (sampleRate);
    filter.prepareToPlay (sampleRate, samplesPerBlock, outputChannels);
    adsr.setSampleRate (sampleRate);
    gain.prepare (spec);
    
    gain.setGainLinear (0.1f);
    
    isPrepared = true;
}

void SynthVoice::renderNextBlock(
    juce::AudioBuffer<float>& outputBuffer,
    int startSample,
    int numSamples)
{
    jassert(isPrepared);

    if (!isVoiceActive() || numSamples <= 0)
        return;

    synthBuffer.setSize(outputBuffer.getNumChannels(),
        numSamples, false, false, true);

    synthBuffer.clear();

    juce::dsp::AudioBlock<float> audioBlock{ synthBuffer };

    osc.getNextAudioBlock(audioBlock);

    adsr.applyEnvelopeToBuffer(synthBuffer, 0, numSamples);

    float modulator = filterAdsr.getNextSample();

    for (int i = 1; i < numSamples; ++i)
        filterAdsr.getNextSample();

    filter.updateParameters(modulator,
        currentFilterType,
        currentCutoff,
        currentResonance);

    filter.process(synthBuffer);

    gain.process(
        juce::dsp::ProcessContextReplacing<float>(audioBlock));

    for (int channel = 0;
        channel < outputBuffer.getNumChannels();
        ++channel)
    {
        outputBuffer.addFrom(channel, startSample,
            synthBuffer, channel,
            0, numSamples);
    }

    if (!adsr.isActive())
        clearCurrentNote();
}

void SynthVoice::updateFilter (const int filterType, const float frequency, const float resonance)
{
    currentFilterType = filterType;
    currentCutoff = frequency;
    currentResonance = resonance;

}
