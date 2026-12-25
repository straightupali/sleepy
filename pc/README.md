# Sleepy on your PC

Links this PC to Sleepy over WiFi: runs the macro buttons, sends what is playing and the PC's numbers.

## Start
1. Install [Python](https://www.python.org/downloads/) 3.10 or newer (tick "Add python.exe to PATH").
2. Double-click `setup.bat`.
3. Type the PIN: the 6 digits on Sleepy under Settings > MORE.

A moon appears in the tray, next to the clock. Right-click it to start with Windows, change the PIN, or forget the buttons you allowed. Buttons are set on Sleepy's phone page, in the PC tab.

## Numbers that need something extra

| Number | What to do |
|---|---|
| CPU temperature | Some laptops report it by themselves. If not, run [LibreHardwareMonitor](https://github.com/LibreHardwareMonitor/LibreHardwareMonitor) as administrator and switch on Options > Remote web server > Run |
| FPS | Run RivaTuner Statistics Server (it comes with MSI Afterburner) |
| Claude usage | Right-click the moon > Claude usage from Claude Code. Needs a Pro, Max or Ultra plan and shows up after your next message in Claude Code |
| GPU | NVIDIA works by itself. AMD and Intel need LibreHardwareMonitor |

## If it does not connect
- Both have to be on the same WiFi. Guest networks often keep devices apart.
- If `sleepy.local` is not found, use the IP address from Sleepy's WiFi screen: `.venv\Scripts\python sleepy_pc.py --host 192.168.1.50`. It is remembered.
- The log is in `%APPDATA%\Sleepy\log.txt`.
- Windows does not let a normal program press keys in a program that runs as administrator.

## Good to know
- The app connects out to Sleepy. Nothing on the PC listens for connections.
- The PIN and the buttons travel over your WiFi without encryption, so do not put passwords in a "Type text" button.
- One PC at a time. A new one takes over; on the old one, right-click the moon > Link this PC to take it back.
