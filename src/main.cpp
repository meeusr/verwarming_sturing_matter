#include <Arduino.h>
#include <Matter.h>
#include <Preferences.h>

constexpr uint8_t RELAY_COUNT = 4;
constexpr char MATTER_DISCRIMINATOR_KEY[] = "matterDisc";
constexpr char MATTER_SETUP_PASSCODE_KEY[] = "matterPin";

// Change these GPIOs to match the relay board wiring.
constexpr uint8_t relayPins[RELAY_COUNT] = {4, 5, 6, 7};

// Set true for relay modules that switch on with GPIO LOW.
constexpr bool RELAY_ACTIVE_LOW = true;

constexpr const char *relayNames[RELAY_COUNT] = {
    "Heating zone 1",
    "Heating zone 2",
    "Heating zone 3",
    "Heating zone 4",
};

MatterOnOffPlugin relays[RELAY_COUNT];
Preferences preferences;

uint16_t matterDiscriminator = 0;
uint32_t matterSetupPasscode = 0;

bool loadOrCreateMatterCredentials()
{
    matterDiscriminator = preferences.getUShort(MATTER_DISCRIMINATOR_KEY, 0xFFFF);
    matterSetupPasscode = preferences.getUInt(MATTER_SETUP_PASSCODE_KEY, 0);

    if (matterDiscriminator == 0xFFFF)
    {
        matterDiscriminator = static_cast<uint16_t>(esp_random() & 0x0FFF);
        preferences.putUShort(MATTER_DISCRIMINATOR_KEY, matterDiscriminator);
    }

    if (matterSetupPasscode == 0)
    {
        for (uint8_t attempt = 0; attempt < 100; attempt++)
        {
            uint32_t candidate = 10000000UL + (esp_random() % 90000000UL);
            if (Matter.setSetupPasscode(candidate))
            {
                matterSetupPasscode = candidate;
                preferences.putUInt(MATTER_SETUP_PASSCODE_KEY, matterSetupPasscode);
                break;
            }
        }

        if (matterSetupPasscode == 0)
        {
            return false;
        }
    }

    if (!Matter.setSetupDiscriminator(matterDiscriminator))
    {
        return false;
    }
    if (matterSetupPasscode != 0 && preferences.getUInt(MATTER_SETUP_PASSCODE_KEY, 0) == matterSetupPasscode)
    {
        return Matter.setSetupPasscode(matterSetupPasscode);
    }

    return false;
}

bool relayOnLevel()
{
    return RELAY_ACTIVE_LOW ? LOW : HIGH;
}

bool relayOffLevel()
{
    return RELAY_ACTIVE_LOW ? HIGH : LOW;
}

void setRelayPin(uint8_t relayIndex, bool on)
{
    digitalWrite(relayPins[relayIndex], on ? relayOnLevel() : relayOffLevel());
}

static void halt(const char *reason)
{
    Serial.println(reason);
    Serial.println("Halting.");
    while (true)
    {
        delay(1000);
    }
}

void setup()
{
    Serial.begin(115200);

    for (uint8_t i = 0; i < RELAY_COUNT; i++)
    {
        pinMode(relayPins[i], OUTPUT);
        setRelayPin(i, false);
    }

    if (!Matter.isNetworkSupported(MATTER_NETWORK_THREAD))
    {
        halt("Matter-over-Thread is not supported by this build.");
    }
    if (!Matter.isBLECommissioningEnabled())
    {
        halt("CHIPoBLE commissioning is disabled. Rebuild with Matter CHIPoBLE enabled.");
    }
    if (!Matter.selectNetwork(MATTER_NETWORK_THREAD))
    {
        halt("Could not select Matter-over-Thread.");
    }

    preferences.begin("heating-matter", false);

    for (uint8_t i = 0; i < RELAY_COUNT; i++)
    {
        String key = String("relay") + i;
        bool initialState = preferences.getBool(key.c_str(), false);

        if (!relays[i].begin(initialState))
        {
            halt("Could not create a relay Matter endpoint.");
        }

        relays[i].onChangeOnOff([i](bool state) -> bool
        {
            setRelayPin(i, state);

            String key = String("relay") + i;
            preferences.putBool(key.c_str(), state);

            Serial.printf("Relay %u (%s): %s\r\n",
                          i + 1,
                          relayNames[i],
                          state ? "ON" : "OFF");
            return true;
        });

        setRelayPin(i, initialState);
    }

    matterSetExampleIdentity("4-channel heating relay");
    if (!loadOrCreateMatterCredentials())
    {
        halt("Could not create or restore Matter commissioning credentials.");
    }
    Matter.begin();

    if (!Matter.isStackStarted())
    {
        halt("Matter stack could not start.");
    }

    Serial.println("Matter device: 4-channel heating relay");
    Serial.printf("BLE commissioning: %s\r\n",
                  Matter.isBLECommissioningEnabled() ? "enabled" : "disabled");
    Serial.printf("Thread Network Commissioning endpoint: %u\r\n",
                  Matter.getNetworkEndPointId(MATTER_NETWORK_THREAD));
    Serial.println("Commission this device through Home Assistant.");
    Serial.printf("Matter discriminator: %u\r\n", matterDiscriminator);
    Serial.printf("Matter setup PIN: %lu\r\n", static_cast<unsigned long>(matterSetupPasscode));
}

void loop()
{
    // Do not call matterRestartIfNoFabric() here: before first commissioning,
    // isDeviceCommissioned() is false and that helper restarts the device.
    static uint32_t lastStatusPrint = 0;
    uint32_t now = millis();

    if (now - lastStatusPrint >= 10000)
    {
        lastStatusPrint = now;
        Serial.printf("Matter: commissioned=%s, Thread=%s, online=%s\r\n",
                      Matter.isDeviceCommissioned() ? "yes" : "no",
                      Matter.isThreadConnected() ? "connected" : "not connected",
                      Matter.isOnline() ? "yes" : "no");

        if (!Matter.isDeviceCommissioned())
        {
            Serial.printf("Manual pairing code: %s\r\n",
                          Matter.getManualPairingCode().c_str());
            Serial.printf("QR code URL: %s\r\n",
                          Matter.getOnboardingQRCodeUrl().c_str());
        }
    }

    delay(500);
}
