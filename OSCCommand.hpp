
#pragma once

#include <juce_osc/juce_osc.h>

class OSCCommand
{
public:

    OSCCommand(const juce::String& address)
        : commandAddress(address),
        echo(false)
    {
    }

    virtual ~OSCCommand() = default;

    virtual void Execute(const juce::OSCMessage& message) {}

    virtual bool ExecuteWithEcho(const juce::OSCMessage& message)
    {
        return false;
    }

    juce::String GetAddress() const
    {
        return commandAddress;
    }

    bool IsMyAddress(const juce::String& address) const
    {
        return commandAddress.equalsIgnoreCase(address);
    }

    void EnableEcho()
    {
        echo = true;
    }

    bool NeedEcho() const
    {
        return echo;
    }

private:

    juce::String commandAddress;
    bool echo;

protected:

    int GetIntArgument(const juce::OSCMessage& message, int argumentIndex)
    {
        if (argumentIndex >= message.size())
            return 0;

        const auto& argument = message[argumentIndex];

        if (argument.isInt32())
            return argument.getInt32();

        return 0;
    }

    float GetFloatArgument(const juce::OSCMessage& message, int argumentIndex)
    {
        if (argumentIndex >= message.size())
            return 0.0f;

        const auto& argument = message[argumentIndex];

        if (argument.isFloat32())
            return argument.getFloat32();

        if (argument.isInt32())
            return static_cast<float>(argument.getInt32());

        return 0.0f;
    }

    bool IsValidNumericalArgument(
        const juce::OSCMessage& message,
        int argumentIndex)
    {
        if (argumentIndex >= message.size())
            return false;

        const auto& argument = message[argumentIndex];

        return argument.isFloat32() || argument.isInt32();
    }
};

class BRT_1SOURCEAudioProcessor;


//LISTENER--------------------------------------------------------------------------------------------------------------------------

class COSCCommand_EnableEffect : public OSCCommand
{
public:

    using Callback = bool (BRT_1SOURCEAudioProcessor::*)(std::string, bool);

    COSCCommand_EnableEffect(const juce::String& _command, Callback _callback, BRT_1SOURCEAudioProcessor* _processor)
        : callback{ _callback },
        processor{ _processor },
        OSCCommand{ _command }
    {
    }

    bool ExecuteWithEcho(const juce::OSCMessage& message) override
    {
        if (message.size() != 2)
            return false;

        if (!message[0].isString() || !message[1].isString())
            return false;

        std::string listenerID = message[0].getString().toStdString();

        juce::String enableArgument = message[1].getString();

        bool _enable;

        if (enableArgument.equalsIgnoreCase("true"))
            _enable = true;
        else if (enableArgument.equalsIgnoreCase("false"))
            _enable = false;
        else
            return false;

        return (processor->*callback)(listenerID, _enable);
    }

private:

    Callback callback;
    BRT_1SOURCEAudioProcessor* processor;
};