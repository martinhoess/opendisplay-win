#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace od {

// Encode mode / preset strings match config.json flat keys (usbEncodeMode, ...).
enum class EncodeMode { Dynamic, Fixed };
enum class EncodePreset { Speed, Balanced, Quality };

struct Config {
    // iPad addresses, in menu order; one sender (and one virtual monitor) per
    // entry. Empty until the user configures a device. A config from the
    // single-iPad version (a bare "ip") loads as a one-entry list.
    // Each entry is "<address>[ <nickname>]".
    std::vector<std::string> devices;
    // Parallel to devices: mDNS TXT id= when known (empty if added by hand).
    // Lets us re-find an iPad after its Wi-Fi address changes.
    std::vector<std::string> deviceIds;
    // Parallel to devices: "1" when the id was learned from the Wi-Fi hello at
    // a typed-in address. Such an entry stays keyed by its address: a hello
    // there with another id replaces it (the router gave the IP to another
    // iPad). Ids from Nearby (mDNS) are never replaced this way.
    std::vector<std::string> deviceIdFromHello;

    // Learned USB serial <-> hello.id bindings (parallel arrays). USB serial is
    // known at plug; TXT id arrives in hello. Used to merge Nearby rows when
    // more than one Wi-Fi device is visible (never guess without this).
    std::vector<std::string> usbLinkSerials;
    std::vector<std::string> usbLinkIds;
    // Learned panel size per hello.id (parallel arrays, "<long>x<short>"): the
    // largest hello seen. Since upstream #357 a hello carries the window, so
    // a Split View connect builds at this size instead (no UAC, no rebuild).
    std::vector<std::string> panelIds;
    std::vector<std::string> panelSizes;
    uint16_t port = 9000;         // the iPad receiver's fixed listen port
    bool autoReconnect = true;    // start streaming automatically on launch

    // Virtual display driver: "auto" (MTT VDD if installed, else Parsec VDD),
    // "mtt" or "parsec". An explicit choice is never silently swapped; if its
    // driver is missing the tray says so.
    std::string displayBackend = "auto";

    // When USB is in use and the cable drops (or USB dial fails), fall back to
    // the configured Wi-Fi address. Default ON matches today's behavior.
    bool usbWifiFailover = true;

    // Pace by the receiver's display rate and maxFrameRate only, ignoring its
    // decode budget (hello videoCaps maxPixelsPerSecond). The iPad Air 2 and
    // mini 4 announce H.264 Level 4.2, which holds a 2048x1536 panel to 42 fps.
    // Default OFF keeps the receiver's limit. Config file only, no Settings UI.
    bool ignoreDecodeBudget = false;

    // Simple Picture control: "speed" | "balanced" | "quality".
    // Always Dynamic under the hood when separateUsbWifiPicture is false.
    std::string picturePreset = "speed";

    // Off (default): one picturePreset drives both USB and Wi-Fi (Dynamic).
    // On: use the per-transport mode/preset fields below.
    bool separateUsbWifiPicture = false;

    // Per-transport encode prefs (flat JSON). Used when separateUsbWifiPicture
    // is on; otherwise kept in sync with picturePreset + Dynamic on Save.
    std::string usbEncodeMode = "dynamic";     // "dynamic" | "fixed"
    std::string usbEncodePreset = "speed";     // "speed" | "balanced" | "quality"
    std::string wifiEncodeMode = "dynamic";
    std::string wifiEncodePreset = "speed";

    // Entry `index` takes its id from the Wi-Fi hello: no id yet (typed-in
    // address) or one learned that way.
    bool IdFollowsHello(size_t index) const
    {
        return index >= deviceIds.size() || deviceIds[index].empty() ||
               (index < deviceIdFromHello.size() && deviceIdFromHello[index] == "1");
    }

    // Loads the saved config; returns defaults if the file is missing/invalid.
    static Config Load();

    // Writes the config (creating the directory if needed). Best-effort.
    void Save() const;

    // When separateUsbWifiPicture is false, copy picturePreset into both
    // transports as Dynamic. No-op when separate is on.
    void SyncTransportsFromPicturePreset();

    // Record that this Apple USB serial presented hello.id (USB session).
    void RememberUsbSerialId(const std::string& serial, const std::string& id);
    // Empty if we have not seen hello for this serial yet.
    std::string IdForUsbSerial(const std::string& serial) const;

    // Record / look up the panel size (long x short side) for a hello.id.
    // PanelForId returns false (and leaves the outputs) if none is known.
    void RememberPanel(const std::string& id, uint32_t longSide, uint32_t shortSide);
    bool PanelForId(const std::string& id, uint32_t& longSide, uint32_t& shortSide) const;

    // Drop leftover USB-discovery rows (127.0.0.1 / ::1 / localhost as the
    // primary Your iPads address). Real Nearby (Wi-Fi) adds keep a LAN IP;
    // USB is only a transport for those. Returns how many entries removed.
    size_t PruneUsbOnlyDevices();

    // Full path to the config file (also used to derive the app data dir).
    static std::wstring FilePath();
};

inline EncodeMode ParseEncodeMode(const std::string& s)
{
    return (s == "fixed") ? EncodeMode::Fixed : EncodeMode::Dynamic;
}

inline EncodePreset ParseEncodePreset(const std::string& s)
{
    if (s == "balanced")
        return EncodePreset::Balanced;
    if (s == "quality")
        return EncodePreset::Quality;
    return EncodePreset::Speed;
}

inline const char* EncodeModeName(EncodeMode m)
{
    return m == EncodeMode::Fixed ? "fixed" : "dynamic";
}

inline const char* EncodePresetName(EncodePreset p)
{
    switch (p) {
        case EncodePreset::Balanced: return "balanced";
        case EncodePreset::Quality: return "quality";
        default: return "speed";
    }
}

} // namespace od
