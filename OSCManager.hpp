
#pragma once

#include <juce_core/juce_core.h>
#include <juce_osc/juce_osc.h>
#include <vector>
#include <memory>
#include "OSCCommand.hpp"
#include "OSCCommandList.hpp"

#include <queue>

//Hereda de las clases de JUCE para rebir mensaje OSC
class OSCManager : private juce::OSCReceiver::Listener<juce::OSCReceiver::MessageLoopCallback>
{
public:

    enum class Level
    {
        Debug,
        Info,
        Warning,
        Error
    };


    OSCManager() = default;


    ~OSCManager()
    {
        Shutdown();
    }


    // ============================================================
    // SETUP
    // ============================================================
	//listenPort: puerto en el que escucha el receptor OSC
    bool Setup(int listenPort)
    {
        Shutdown();

        // Register listener
        oscReceiver.addListener(this);

        // Start receiver
        receiverInitialized = oscReceiver.connect(listenPort);

        if (!receiverInitialized)
        {
            oscReceiver.removeListener(this);
            DBG("[BONGO][ERROR] Could not start OSC receiver on port "
                + juce::String(listenPort));
            return false;
        }

        DBG("[BONGO][INFO] OSC receiver listening on port "
            + juce::String(listenPort));

        return true;
    }


    bool ConnectSender(const juce::String& ip, int port)
    {
        if (senderInitialized)
            oscSender.disconnect();

        senderInitialized = oscSender.connect(ip, port);

        if (!senderInitialized)
        {
            DBG("[BONGO][ERROR] Could not connect OSC sender to "
                + ip + ":" + juce::String(port));
            return false;
        }

        DBG("[BONGO][INFO] OSC sender connected to "
            + ip + ":" + juce::String(port));

        return true;
    }


    void Shutdown()
    {
        if (receiverInitialized)
        {
            oscReceiver.removeListener(this);
            oscReceiver.disconnect();
            receiverInitialized = false;
        }

        if (senderInitialized)
        {
            oscSender.disconnect();
            senderInitialized = false;
        }

        const juce::ScopedLock lock(receiveLock);
        std::queue<juce::OSCMessage> emptyQueue;
        receivedMessages.swap(emptyQueue);
    }


    // ============================================================
    // SEND
    // ============================================================

    bool SendMessage(const juce::OSCMessage& message)
    {
        if (!senderInitialized)
            return false;

        return oscSender.send(message);
    }


    // ============================================================
    // RECEIVE
    // ============================================================

    bool ReceiveMessage(juce::OSCMessage& message)
    {
        const juce::ScopedLock lock(receiveLock);

        if (receivedMessages.empty())
            return false;

        message = receivedMessages.front();
        receivedMessages.pop();

        return true;
    }

    void ProcessMessages()
    {
        juce::OSCMessage message("/empty");
        while (ReceiveMessage(message))
        {
            bool commandFound = false;

            for (const auto& command : commandsList){
                if (command->IsMyAddress(message.getAddressPattern().toString())){

                    commandFound = true;
                    command->ExecuteWithEcho(message);
                    break;
                }
            }

            if (!commandFound){
                Warning("OSCManager", "Unknown OSC command: " + message.getAddressPattern().toString());
            }
        }
    }


    // ============================================================
    // LOG
    // ============================================================

    void Debug(const juce::String& source, const juce::String& message)
    {
        Log(Level::Debug, source, message);
    }


    void Info(const juce::String& source, const juce::String& message)
    {
        Log(Level::Info, source, message);
    }


    void Warning(const juce::String& source, const juce::String& message)
    {
        Log(Level::Warning, source, message);
    }


    void Error(const juce::String& source, const juce::String& message)
    {
        Log(Level::Error, source, message);
    }


    // ============================================================
    // STATUS
    // ============================================================

    bool IsSenderInitialized() const
    {
        return senderInitialized;
    }


    bool IsReceiverInitialized() const
    {
        return receiverInitialized;
    }

    void SetProcessor(BRT_1SOURCEAudioProcessor* processor)
    {
        this->processor = processor;
    }

    template <typename T>
    void CreateCommandWithEcho(const juce::String& command, typename T::Callback callback)
    {
        std::shared_ptr<T> newCommand = std::make_shared<T>(command, callback, processor);

        newCommand->EnableEcho();

        commandsList.push_back(newCommand);
    }


private:

    // ============================================================
    // OSC SENDER
    // ============================================================

    juce::OSCSender oscSender;
    bool senderInitialized = false;


    // ============================================================
    // OSC RECEIVER
    // ============================================================

    juce::OSCReceiver oscReceiver;
    bool receiverInitialized = false;


    // ============================================================
    // MESSAGE QUEUE
    // ============================================================

    std::queue<juce::OSCMessage> receivedMessages;
    juce::CriticalSection receiveLock;


    BRT_1SOURCEAudioProcessor* processor = nullptr;
    std::vector<std::shared_ptr<OSCCommand>> commandsList;


    // ============================================================
    // RECEIVER CALLBACK
    // ============================================================

    void oscMessageReceived(const juce::OSCMessage& message) override
    {
        const juce::ScopedLock lock(receiveLock);

        receivedMessages.push(message);
    }


    // ============================================================
    // INTERNAL LOGGING
    // ============================================================

    void Log(Level level, const juce::String& source, const juce::String& message){
        juce::String levelText;

        switch (level)
        {
        case Level::Debug:   levelText = "DEBUG";   break;
        case Level::Info:    levelText = "INFO";    break;
        case Level::Warning: levelText = "WARNING"; break;
        case Level::Error:   levelText = "ERROR";   break;
        }

        juce::OSCMessage oscMessage("/BRT-Plugin/log");

        oscMessage.addArgument(juce::OSCArgument(levelText));
        oscMessage.addArgument(juce::OSCArgument(source));
        oscMessage.addArgument(juce::OSCArgument(message));

        if (!SendMessage(oscMessage))
        {
            DBG("[BRT-Plugin][" + levelText + "][" + source + "] " + message);
        }
    }

};
