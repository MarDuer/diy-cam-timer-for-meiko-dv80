#include "settings.h"

#include <Preferences.h>

namespace {

constexpr char kNamespace[] = "cam-timer";
constexpr char kChannelsKey[] = "channels";
constexpr char kCycleKey[] = "cycleDs";

// Stored form of a channel. Kept separate from Channel so that the runtime
// struct can change without changing what is already on the board.
struct StoredChannel {
  uint8_t enabled;
  uint16_t startDs;
  uint16_t endDs;
};

constexpr size_t kStoredSize = sizeof(StoredChannel) * kChannelCount;

}  // namespace

void loadChannels(Channel channels[kChannelCount]) {
  Preferences prefs;
  prefs.begin(kNamespace, true);  // read-only
  StoredChannel stored[kChannelCount];
  bool valid = prefs.getBytesLength(kChannelsKey) == kStoredSize &&
               prefs.getBytes(kChannelsKey, stored, kStoredSize) == kStoredSize;
  prefs.end();

  for (uint8_t i = 0; i < kChannelCount; i++) {
    if (valid) {
      channels[i].enabled = stored[i].enabled != 0;
      channels[i].startDs = stored[i].startDs;
      channels[i].endDs = stored[i].endDs;
    } else {
      channels[i].enabled = false;
      channels[i].startDs = 0;
      channels[i].endDs = 0;
    }
    channels[i].permanent = false;
  }
}

void saveChannels(const Channel channels[kChannelCount]) {
  StoredChannel stored[kChannelCount];
  for (uint8_t i = 0; i < kChannelCount; i++) {
    stored[i].enabled = channels[i].enabled ? 1 : 0;
    stored[i].startDs = channels[i].startDs;
    stored[i].endDs = channels[i].endDs;
  }

  Preferences prefs;
  prefs.begin(kNamespace, false);
  prefs.putBytes(kChannelsKey, stored, kStoredSize);
  prefs.end();
}

uint16_t loadCycleDeciSec() {
  Preferences prefs;
  prefs.begin(kNamespace, true);  // read-only
  uint16_t cycleDs = prefs.getUShort(kCycleKey, kDefaultCycleDeciSec);
  prefs.end();
  return cycleDs;
}

void saveCycleDeciSec(uint16_t cycleDs) {
  Preferences prefs;
  prefs.begin(kNamespace, false);
  prefs.putUShort(kCycleKey, cycleDs);
  prefs.end();
}
