// constool - Windows COM (serial) port access.
//
// Ports are enumerated via SetupAPI (GUID_DEVINTERFACE_COMPORT / Ports class, with friendly
// names such as "USB-SERIAL CH340 (COM3)") with a registry fallback
// (HKLM\HARDWARE\DEVICEMAP\SERIALCOMM). Reading runs on a background thread using overlapped
// I/O; data callbacks are invoked on that thread (use Application::post to touch the UI, or
// SerialTerminal which does this for you).
//
// The special port name "loop://" opens a built-in loopback device (everything written is
// echoed back after a short delay), so serial UIs can be exercised without hardware.
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace ct::serial {

struct PortInfo {
    std::string name;          // "COM3" (or "loop://")
    std::string description;   // friendly name, e.g. "USB-SERIAL CH340 (COM3)"
    std::string hardwareId;    // e.g. "USB\\VID_1A86&PID_7523" (may be empty)
};

// Enumerate present serial ports, sorted by port number. includeLoopback adds "loop://".
std::vector<PortInfo> enumeratePorts(bool includeLoopback = false);

enum class Parity : uint8_t { None, Odd, Even, Mark, Space };
enum class StopBits : uint8_t { One, OnePointFive, Two };
enum class FlowControl : uint8_t { None, Hardware /* RTS/CTS */, Software /* XON/XOFF */ };

struct PortSettings {
    uint32_t baudRate = 115200;
    uint8_t dataBits = 8;           // 5..8
    Parity parity = Parity::None;
    StopBits stopBits = StopBits::One;
    FlowControl flow = FlowControl::None;
    bool dtr = true;
    bool rts = true;
};

std::string toString(const PortSettings& s);    // "115200 8N1, no flow control"
const std::vector<uint32_t>& standardBaudRates(); // 300 ... 921600
const char* parityName(Parity p);               // "None", "Odd", ...
const char* stopBitsName(StopBits s);           // "1", "1.5", "2"
const char* flowControlName(FlowControl f);     // "None", "RTS/CTS", "XON/XOFF"

struct ModemStatus { bool cts = false, dsr = false, ring = false, rlsd = false; };

class SerialPort {
public:
    SerialPort();
    ~SerialPort();                   // closes
    SerialPort(const SerialPort&) = delete;
    SerialPort& operator=(const SerialPort&) = delete;

    bool open(const std::string& name, const PortSettings& settings, std::string* error = nullptr);
    void close();                    // stops the reader thread
    bool isOpen() const;
    const std::string& portName() const { return name_; }
    const PortSettings& settings() const { return settings_; }
    bool reconfigure(const PortSettings& settings, std::string* error = nullptr);

    // Writes synchronously (with a timeout of ~2 s); returns bytes written.
    size_t write(const void* data, size_t len);
    size_t write(std::string_view s) { return write(s.data(), s.size()); }

    // Start the background reader. onData receives raw bytes; onError is invoked once if the
    // device disappears / fails (the port is then closed). Callbacks run on the reader thread.
    void startReading(std::function<void(std::string_view data)> onData,
                      std::function<void(const std::string& error)> onError = {});
    void stopReading();

    bool setDTR(bool on);
    bool setRTS(bool on);
    ModemStatus modemStatus() const;
    bool sendBreak(int milliseconds = 250);
    bool flush();                    // purge driver buffers

    uint64_t bytesReceived() const { return rx_.load(); }
    uint64_t bytesSent() const { return tx_.load(); }
    std::string lastError() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    std::string name_;
    PortSettings settings_;
    std::atomic<uint64_t> rx_{0}, tx_{0};
};

}  // namespace ct::serial
