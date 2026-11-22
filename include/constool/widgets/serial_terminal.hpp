// constool - serial console widget: port/baud selection, connect/disconnect, receive view
// (text or hex dump), send line with selectable line ending, modem status and counters.
#pragma once

#include <atomic>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "constool/core/widget.hpp"
#include "constool/serial/serial_port.hpp"

namespace ct {

class ComboBox;
class Button;
class TextBox;
class LogView;
class Label;
class CheckBox;

class SerialTerminal : public Widget {
public:
    enum class LineEnding : uint8_t { None, CR, LF, CRLF };
    enum class ViewMode : uint8_t { Text, Hex };

    SerialTerminal();
    ~SerialTerminal() override;

    // Programmatic control (the built-in toolbar does the same).
    void refreshPorts();                              // re-enumerate (includes loop://)
    bool connect(const std::string& port, const serial::PortSettings& settings, std::string* error = nullptr);
    void disconnect();
    bool isConnected() const;
    void send(std::string_view text);                 // appends the selected line ending
    void sendRaw(std::string_view bytes);
    void setLineEnding(LineEnding le) { lineEnding_ = le; }
    void setViewMode(ViewMode m);
    void setLocalEcho(bool e) { localEcho_ = e; }
    void clearView();
    serial::SerialPort& port() { return *port_; }

    std::function<void(bool connected)> onConnectionChanged;
    std::function<void(std::string_view data)> onData;   // UI thread

    // Layout: toolbar row (port combo, baud combo, format combo, Connect button, status),
    // receive view (LogView) filling the middle, send row (TextBox + Send button + EOL combo).
    void layout() override;
    void paint(Painter& p) override;

private:
    void received(std::string data);                  // UI thread
    void updateStatus();

    std::unique_ptr<serial::SerialPort> port_;
    std::vector<serial::PortInfo> ports_;
    ComboBox* portBox_ = nullptr;
    ComboBox* baudBox_ = nullptr;
    ComboBox* formatBox_ = nullptr;
    ComboBox* eolBox_ = nullptr;
    ComboBox* viewBox_ = nullptr;
    Button* connectBtn_ = nullptr;
    Button* sendBtn_ = nullptr;
    CheckBox* echoBox_ = nullptr;
    Label* status_ = nullptr;
    LogView* view_ = nullptr;
    TextBox* input_ = nullptr;
    LineEnding lineEnding_ = LineEnding::CRLF;
    ViewMode viewMode_ = ViewMode::Text;
    bool localEcho_ = true;
    std::string pendingLine_;                         // text mode: partial line not yet terminated
    std::shared_ptr<std::atomic<bool>> alive_;        // guards posted callbacks after destruction
    TimerId statusTimer_ = 0;
};

}  // namespace ct
