#undef NDEBUG
#include <AdcLadderDecode.h>
#include <Arduino.h>
#include <BoardConfig.h>
#include <FrontBackConfirmChord.h>
#include <PowerManager.h>

#include <array>
#include <cassert>
#include <cstdint>
#include <utility>
#include <vector>

namespace {
unsigned long clockMs;
std::array<int, 64> levels;
std::array<int, 64> adcMv;
std::vector<std::pair<int, int>> modes;
std::vector<int> reads;
std::vector<int> restoredAdcPins;
std::vector<int> rtcPullsDisabled;
int rtcPullsEnabled;
int domainOverrides;
int heldPin;
uint64_t wakeMask;
int wakeMode;
int resetReason, wakeCause;
uint64_t wakeStatus;
constexpr int ESP_RST_DEEPSLEEP = 5, ESP_SLEEP_WAKEUP_EXT1 = 3;
constexpr int ESP_EXT1_WAKEUP_ANY_LOW = 1, ESP_EXT1_WAKEUP_ANY_HIGH = 2, ESP_EXT1_WAKEUP_ALL_LOW = 3;
constexpr int ESP_PD_DOMAIN_RTC_PERIPH = 1, ESP_PD_OPTION_ON = 1, ADC_11db = 3;
using esp_sleep_ext1_wakeup_mode_t = int;
struct SleepEntered {};
}  // namespace

void pinMode(int pin, int mode) {
  assert(pin >= 0);
  modes.emplace_back(pin, mode);
}
void digitalWrite(int pin, int level) { levels.at(pin) = level; }
int digitalRead(int pin) {
  reads.push_back(pin);
  return levels.at(pin);
}
void delay(unsigned long ms) { clockMs += ms; }
void delayMicroseconds(unsigned int) {}
unsigned long millis() { return clockMs; }
void gpio_hold_dis(gpio_num_t) {}
void gpio_hold_en(gpio_num_t pin) { heldPin = pin; }
void gpio_set_level(gpio_num_t, int) {}
void gpio_set_direction(gpio_num_t, gpio_mode_t) {}
void gpio_pullup_dis(gpio_num_t) {}
void gpio_pulldown_dis(gpio_num_t) {}
bool rtc_gpio_is_valid_gpio(gpio_num_t pin) { return pin >= 0 && pin <= 21; }
void rtc_gpio_pullup_dis(gpio_num_t pin) { rtcPullsDisabled.push_back(pin); }
void rtc_gpio_pulldown_dis(gpio_num_t pin) { rtcPullsDisabled.push_back(pin); }
void rtc_gpio_pullup_en(gpio_num_t) { ++rtcPullsEnabled; }
void rtc_gpio_pulldown_en(gpio_num_t) { ++rtcPullsEnabled; }
void rtc_gpio_deinit(gpio_num_t pin) { restoredAdcPins.push_back(pin); }
void esp_sleep_pd_config(int domain, int option) {
  assert(domain == ESP_PD_DOMAIN_RTC_PERIPH && option == ESP_PD_OPTION_ON);
  ++domainOverrides;
}
void esp_sleep_enable_ext1_wakeup(uint64_t mask, esp_sleep_ext1_wakeup_mode_t mode) {
  wakeMask = mask;
  wakeMode = mode;
}
int esp_reset_reason() { return resetReason; }
int esp_sleep_get_wakeup_cause() { return wakeCause; }
uint64_t esp_sleep_get_ext1_wakeup_status() { return wakeStatus; }

namespace freeink {
static uint32_t releaseWakeMagic;
constexpr uint32_t RELEASE_WAKE_MAGIC = 0x52454c57;
static PowerManager::PowerPinCheck powerPinCheckResult;
#include "wake_helpers.inc"
#include "wake_methods.inc"
void PowerManager::deepSleep() { throw SleepEntered{}; }
namespace adc {
void setAttenuation(int) {}
}  // namespace adc
}  // namespace freeink

class InputManager {
 public:
  static constexpr int BUTTON_ADC_PIN_1 = 0, BUTTON_ADC_PIN_2 = 1;
  static constexpr uint8_t BTN_POWER = 6;
  uint8_t currentState = 0, lastState = 0, pressedEvents = 0, releasedEvents = 0;
  unsigned long lastDebounceTime = 0, buttonPressStart = 0, buttonPressFinish = 0;
  unsigned long powerButtonPressStart = 0, powerButtonPressFinish = 0;
  unsigned long DEBOUNCE_DELAY = 5;
  bool touchPressedEvent = false, touchReleasedEvent = false, touchLongPressEvent = false;
  bool multiTouchSwipeEvent = false, multiTouchRotationEvent = false, multiTouchPinchEvent = false;
  bool touchHomeKeyEvent = false, touchHomeKeyTapEvent = false, touchHomeKeyLongEvent = false;
  bool toggleSwitchOn = false, toggleSwitchRaw = false;
  bool touchStarted = false;
  int presenceChecks = 0;
  bool hasToggleSwitch() const { return false; }
  void beginTouch() {}
  void applyLadderPresence() { ++presenceChecks; }
  void begin(bool);
  bool isPowerButtonPhysicallyPressed() const;
  uint8_t getAdcLadderState();
  uint8_t getState() { return getAdcLadderState(); }
  void update();
  void applyStateChange(uint8_t, unsigned long);
  void updateToggleSwitch(unsigned long) {}
  void updateConfirmBackHold(unsigned long) {}
  void updateConfirmPowerHold(unsigned long) {}
  void updateDigitalTwoButton(unsigned long) {}
#include "input_chord_queries.inc"
  static void sampleAdcLadder(int8_t pin, uint8_t, int& raw, int& mv) {
    reads.push_back(pin);
    mv = adcMv.at(pin);
    raw = mv >= 3000 ? 4095 : 1000;
  }
#include "input_ladder_fields.inc"
};
uint8_t powerPinMode() { return INPUT; }
bool cachedGt911Asleep() { return false; }
void driveGt911IntLow(bool) {}
#include "input_methods.inc"

namespace {
void reset() {
  BoardConfig::ACTIVE = BoardConfig::DEFAULT_DEVICE;
  levels.fill(HIGH);
  adcMv.fill(3300);
  resetReason = wakeCause = 0;
  wakeStatus = 0;
  clockMs = 0;
  modes.clear();
  reads.clear();
  restoredAdcPins.clear();
  rtcPullsDisabled.clear();
  rtcPullsEnabled = domainOverrides = 0;
  wakeMask = 0;
  wakeMode = heldPin = -1;
  freeink::powerPinCheckResult = {};
}

void enterSleep() {
  try {
    freeink::PowerManager::deepSleepUntilPowerButton();
  } catch (const SleepEntered&) {
    return;
  }
  assert(false);
}
}  // namespace

int main() {
  constexpr bool frontOnly = FREEINK_SILKSCREEN_FRONT_KEYS_ONLY;
  constexpr int pin = frontOnly ? 1 : 18;
  constexpr bool activeHigh = !frontOnly;
  reset();
  assert(BoardConfig::ACTIVE.input.power == (frontOnly ? -1 : 18));
  assert(BoardConfig::ACTIVE.adcLadders.ladders[1].pin == (frontOnly ? -1 : 4));
  assert(BoardConfig::ACTIVE.power.powerPinIdleCheck == !frontOnly);
  assert(freeink::PowerManager::armPowerButtonWakeup());
  assert(wakeMask == (1ULL << pin));
  assert(wakeMode == (activeHigh ? ESP_EXT1_WAKEUP_ANY_HIGH : ESP_EXT1_WAKEUP_ANY_LOW));
  assert(modes.back() == std::make_pair(pin, INPUT));
  assert(rtcPullsEnabled == 0 && domainOverrides == 0);
  assert(rtcPullsDisabled.size() == 2 && rtcPullsDisabled.front() == pin);

  reset();
  levels[pin] = activeHigh ? LOW : HIGH;
  enterSleep();
  assert(clockMs == 0 && freeink::releaseWakeMagic == 0);
  assert(wakeMask == (1ULL << pin));

  reset();
  levels[pin] = activeHigh ? HIGH : LOW;
  enterSleep();
  assert(clockMs >= BoardConfig::ACTIVE.power.releaseWaitMaxMs);
  assert(clockMs < BoardConfig::ACTIVE.power.releaseWaitMaxMs + 50UL);
  assert(freeink::releaseWakeMagic == freeink::RELEASE_WAKE_MAGIC);
  assert(wakeMode == (activeHigh ? ESP_EXT1_WAKEUP_ANY_LOW : ESP_EXT1_WAKEUP_ANY_HIGH));
  assert(rtcPullsEnabled == 0 && domainOverrides == 0);

  reset();
  InputManager input;
  input.begin(false);
  assert(input.presenceChecks == 1);
  assert(restoredAdcPins == (frontOnly ? std::vector<int>{1} : std::vector<int>{}));
  for (const auto& [gpio, mode] : modes) {
    assert(gpio == 1 || (!frontOnly && (gpio == 4 || gpio == 18)));
    assert(mode == INPUT);
  }
  reads.clear();
  levels[18] = HIGH;
  assert(input.isPowerButtonPhysicallyPressed() == !frontOnly);
  assert(reads.size() == (frontOnly ? 0u : 1u));

  reset();
  if (frontOnly)
    BoardConfig::ACTIVE.adcLadders.ladders[0].pin = -1;
  else
    BoardConfig::ACTIVE.input.power = -1;
  assert(!freeink::PowerManager::armPowerButtonWakeup());
  assert(freeink::PowerManager::waitForPowerButtonRelease());
  assert(wakeMask == 0 && modes.empty());

  reset();
  InputManager waking;
  resetReason = ESP_RST_DEEPSLEEP;
  wakeCause = ESP_SLEEP_WAKEUP_EXT1;
  wakeStatus = 1ULL << pin;
  adcMv[1] = 0;
  waking.begin(false);
  const auto poll = [](InputManager& buttons, int mv) {
    adcMv[1] = mv;
    delay(5);
    return buttons.getAdcLadderState();
  };
  if constexpr (frontOnly) {
    for (int i = 0; i < 5; ++i) assert(poll(waking, 0) == 0);
    // Rolling onto another key or an invalid chord does not end the wake contact.
    for (int i = 0; i < 3; ++i) assert(poll(waking, 1200) == 0);
    assert(poll(waking, 3300) == 0);
    assert(poll(waking, 400) == 0);
    assert(poll(waking, 3300) == 0);
    assert(poll(waking, 3300) == 0);
    assert(poll(waking, 2200) == 0);
    assert(poll(waking, 2200) == (1u << BoardConfig::LadderButton::Confirm));
    for (int sampledPin : reads) assert(sampledPin == 1);
  } else {
    assert(poll(waking, 0) == 0);
    assert(poll(waking, 0) == (1u << BoardConfig::LadderButton::Right));
    adcMv[4] = 0;
    poll(waking, 0);
    assert(poll(waking, 0) & (1u << BoardConfig::LadderButton::Down));
  }

  reset();
  InputManager cold;
  cold.begin(false);
  assert(poll(cold, 0) == 0);
  assert(poll(cold, 0) == (1u << BoardConfig::LadderButton::Right));

  // Run the real outer update/debounce too, rather than only the ADC helper.
  reset();
  InputManager chord;
  chord.begin(false);
  const auto update = [](InputManager& buttons, int mv, unsigned long elapsed = 8) {
    adcMv[1] = mv;
    delay(elapsed);
    buttons.update();
  };
  for (int i = 0; i < 5; ++i) update(chord, 2800);
  assert(chord.currentState == (1u << BoardConfig::LadderButton::Back));
#if FREEINK_SILKSCREEN_FRONT_KEYS_ONLY
  // One crossing sample cannot eat an ordinary key release.
  update(chord, 1966);
  assert(!chord.isFrontChordActive());
  bool normalRelease = false;
  for (int i = 0; i < 5; ++i) {
    update(chord, 3300);
    normalRelease |= chord.releasedEvents != 0;
  }
  assert(normalRelease);
  for (int i = 0; i < 5; ++i) update(chord, 2200);
  assert(chord.currentState == (1u << BoardConfig::LadderButton::Confirm));
  for (int i = 0; i < 7; ++i) update(chord, 1966);
  assert(chord.isFrontChordActive() && chord.currentState == 0);
  assert(chord.pressedEvents == 0 && chord.releasedEvents == 0);
  assert(chord.buttonPressFinish >= chord.buttonPressStart);
  for (int i = 0; i < 110; ++i) {
    update(chord, 1966);
    assert(!chord.wasBackConfirmChord());  // Never sleep with the ladder held.
    assert(chord.currentState == 0 && chord.pressedEvents == 0 && chord.releasedEvents == 0);
  }
  update(chord, 2800);  // Only Select released.
  assert(chord.isFrontChordActive() && !chord.wasBackConfirmChord());
  int events = 0;
  for (int i = 0; i < 6; ++i) {
    update(chord, 3300);
    events += chord.wasBackConfirmChord();
    assert(chord.pressedEvents == 0 && chord.releasedEvents == 0);
  }
  assert(events == 1 && !chord.isFrontChordActive());
  for (int i = 0; i < 5; ++i) update(chord, 2200);
  assert(chord.currentState == (1u << BoardConfig::LadderButton::Confirm));

  // An aborted chord must not leak a release after the outer debounce expires.
  chord.DEBOUNCE_DELAY = 80;
  for (int i = 0; i < 7; ++i) update(chord, 1966);
  for (int i = 0; i < 30; ++i) {
    update(chord, 3300);
    assert(!chord.wasBackConfirmChord());
    assert(chord.pressedEvents == 0 && chord.releasedEvents == 0);
  }

  reset();
  InputManager wakeChord;
  resetReason = ESP_RST_DEEPSLEEP;
  wakeCause = ESP_SLEEP_WAKEUP_EXT1;
  wakeStatus = 1ULL << pin;
  wakeChord.begin(false);
  for (int i = 0; i < 150; ++i) {
    update(wakeChord, 1966);  // A rolled wake contact must never become sleep.
    assert(!wakeChord.wasBackConfirmChord() && !wakeChord.isFrontChordActive());
  }
#else
  // The same voltage remains an ignored chord on regular Silkscreen panels.
  for (int i = 0; i < 150; ++i) update(chord, 1966);
  assert(chord.currentState == (1u << BoardConfig::LadderButton::Back));
#endif
}
