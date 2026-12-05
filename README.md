# DAC8568-SPI – Arduino Due Library

This is a library i've made in 2018 for controlling DAC8568 (8-channel, 16-bit SPI DAC) of Texas Instruments via SPI using a SAM3X8E (Arduino Due) microcontroller
 
## Features
 
- Write to a single channel or to all channels (broadcast)
- All DAC8568 update modes (input register only, update, write + update single/all)
- Per-channel power-up / power-down (1 kΩ, 100 kΩ, high impedance)
- Internal (2.5 V) or external voltage reference
- Clear code register (zero, mid-scale, full-scale)
- LDAC register plus hardware control of the `LDAC` and `CLR` pins
- Direct PIO register writes for the fastest possible pin toggling
 
## Requirements
 
| Requirement | Notes |
|---|---|
| **Arduino Due** | The library uses `g_APinDescription[...].pPort->PIO_SODR/PIO_CODR`, so it only runs on SAM3X boards. |
| **TurboSPI** | Needs a version that provides a global `DMA_SPI` object and a `changeSPIpolarity()` method. |
| **DAC8568** | Any grade (A/B/C/D). |

## Dependencies 

This library uses **TurboSPI** (https://github.com/anydream/TurboSPI)  for fast SPI transfers
 
## Wiring
 
| DAC8568 | Arduino Due | Notes |
|---|---|---|
| `DIN` | MOSI (SPI header) | |
| `SCLK` | SCK (SPI header) | |
| `SYNC` | any digital pin | passed to the constructor as `syncPin` |
| `LDAC` | any digital pin | passed as `ldacPin` |
| `CLR` | any digital pin | passed as `clrPin` |
| `AVDD` | 5 V | |
| `GND` | GND | |
| `VREFIN/VREFOUT` | — | add a capacitor to GND when using the internal reference |
 
> ⚠️ The DAC8568 has no data output (`MISO`): communication is write-only.
 
## Installation
 
1. Copy the library folder to `~/Arduino/libraries/DAC8568/`, or use **Sketch → Include Library → Add .ZIP Library**.
2. Install the TurboSPI library in the same `libraries` folder.
3. Include `DAC8568.h` in your sketch.
 
## SPI frame
 
Every command is a 32-bit word, sent MSB first:
 
```
 31..28   27..24    23..20    19 ............ 4   3..0
[prefix] [control] [address] [   16-bit data   ] [feature]
```
 
| Control | Function | Methods |
|---|---|---|
| `0000` | Write to the input register | `WriteSingleChannel`, `WriteAllChannels` |
| `0001` | Update the DAC register | `UpdateSingleChannel`, `UpdateAllChannels` |
| `0010` | Write to the input register and update all channels | `WriteSingleChannelUpdateAll`, `WriteAllChannelsUpdateAll` |
| `0011` | Write to the input register and update that channel | `WriteSingleChannelUpdateSingle`, `WriteAllChannelsUpdateAll_Broadcast` |
| `0100` | Power-up / power-down | `PowerUp`, `PowerDown_1K_GND`, `PowerDown_100K_GND`, `PowerDown_GND` |
| `0101` | Clear code register | `WriteClearCodeRegisterZero/Mid/FS` |
| `0110` | LDAC register | `WriteLDAC` |
| `0111` | Software reset | `SoftwareReset` |
| `1000` | Internal reference (static mode) | `PowerUpInternalReference`, `PowerDownInternalReference` |
 
Channel addresses: `0` = DAC A … `7` = DAC H, `0b1111` = all channels.
 
## API
 
### Constructor and initialization
 
```cpp
DAC8568(byte syncPin, byte clrPin, byte ldacPin);
void init(bool REFERENCE_MODE, bool LDAC_MODE);
```
 
| Parameter | Values |
|---|---|
| `REFERENCE_MODE` | `INTERNAL_REFERENCE` (2.5 V internal reference) · `EXTERNAL_REFERENCE` |
| `LDAC_MODE` | `SYNCHRONOUS_MODE` (`LDAC` low: the output updates on every write) · `ASYNCHRONOUS_MODE` (`LDAC` high: the output updates when you call `toggleLDAC()`) |
 
`init()` sets up the pins and SPI, selects the reference, powers up all channels, sets the clear code to zero, and zeroes the outputs with a pulse on `CLR`.
 
### Writing data
 
```cpp
void WriteSingleChannel(byte channel, int16_t data);            // input register only
void WriteAllChannels(int16_t data);
void UpdateSingleChannel(byte channel, int16_t data);           // input → DAC register
void UpdateAllChannels(int16_t data);
void WriteSingleChannelUpdateAll(byte channel, int16_t data);
void WriteAllChannelsUpdateAll(int16_t data);
void WriteSingleChannelUpdateSingle(byte channel, int16_t data);
void WriteAllChannelsUpdateAll_Broadcast(int16_t data);
void toggleLDAC();                                              // pulse LDAC
```
 
Output voltage: `Vout = (code / 65536) × VREF × 2`. With the internal reference, this gives roughly 0 V to 5 V.
 
> Note: `data` is declared as `int16_t`. Codes from 32768 to 65535 still work because the bit pattern is unchanged, but the compiler may warn about it. See *Known limitations*.
 
### Channel power
 
```cpp
void PowerUp(uint8_t channelsMask);
void PowerDown_1K_GND(uint8_t channelsMask);    // output to GND through 1 kΩ
void PowerDown_100K_GND(uint8_t channelsMask);  // output to GND through 100 kΩ
void PowerDown_GND(uint8_t channelsMask);       // output in high impedance
void PowerUpInternalReference();
void PowerDownInternalReference();
```
 
### Other
 
```cpp
void WriteClearCodeRegisterZero();   // CLR → 0x0000
void WriteClearCodeRegisterMid();    // CLR → 0x8000
void WriteClearCodeRegisterFS();     // CLR → 0xFFFF
void WriteLDAC(uint8_t channelsMask);
void SoftwareReset();
void DAC8568Write(uint8_t prefix, uint8_t control, uint8_t address,
                  int16_t data, uint8_t feature);  // raw 32-bit frame
```
 
## Example
 
This sketch generates a ramp on channel A and four fixed voltages on channels B–E, which all update at the same moment through `LDAC`.
 
```cpp
#include <Arduino.h>
#include "TurboSPI.h"
#include "DAC8568.h"
 
// Control pins (adjust to your wiring)
#define DAC_SYNC_PIN  10
#define DAC_CLR_PIN    9
#define DAC_LDAC_PIN   8
 
#define CH_A 0
#define CH_B 1
#define CH_C 2
#define CH_D 3
#define CH_E 4
 
DAC8568 dac(DAC_SYNC_PIN, DAC_CLR_PIN, DAC_LDAC_PIN);
 
// Convert a voltage (0..5 V with the internal reference) to a 16-bit code
uint16_t voltsToCode(float volts)
{
  const float FULL_SCALE = 5.0f;           // 2.5 V VREF × gain of 2
  if (volts <= 0.0f)        return 0;
  if (volts >= FULL_SCALE)  return 0xFFFF;
  return (uint16_t)(volts / FULL_SCALE * 65535.0f + 0.5f);
}
 
void setup()
{
  Serial.begin(115200);
 
  // Internal reference, LDAC high: outputs change only on toggleLDAC()
  dac.init(INTERNAL_REFERENCE, ASYNCHRONOUS_MODE);
 
  // Load four voltages into the input registers...
  dac.WriteSingleChannel(CH_B, voltsToCode(1.0));
  dac.WriteSingleChannel(CH_C, voltsToCode(2.0));
  dac.WriteSingleChannel(CH_D, voltsToCode(3.0));
  dac.WriteSingleChannel(CH_E, voltsToCode(4.0));
 
  // ...then update them all at the same moment
  dac.toggleLDAC();
 
  // Power down channels F, G and H (bits 7..5) with a 100 kΩ pull-down to GND
  // (see the note on bit order under "Known limitations")
  dac.PowerDown_100K_GND(0b11100000);
 
  Serial.println("DAC8568 ready");
}
 
void loop()
{
  // Ramp on channel A
  static uint16_t code = 0;
 
  dac.WriteSingleChannelUpdateSingle(CH_A, code);  // write and update channel A at once
  code += 256;                                     // 256 steps per ramp
 
  delayMicroseconds(10);
}
```
 
### Debugging
 
To print each frame over serial, define this macro before including the library:
 
```cpp
#define RS232_DEBUG 1      // prints the 4 bytes of every write to channel A
```
 
## Known limitations
 
- **Arduino Due only**: the direct PIO register writes don't work on AVR or other cores.
- **`data` is `int16_t`**: it should be `uint16_t`, since the DAC is a unipolar 16-bit device.
- **Bit order in channel masks** (`PowerUp`, `PowerDown_*`, `WriteLDAC`): the mask is bit-reversed by `MirroringBytes()` before it is sent. Check on your hardware which bit maps to which channel.
- `DEBUG_DAC8568` needs a `print8bit()` function, which is declared but not implemented.
 
## References
 
- [DAC8568 datasheet – Texas Instruments](https://www.ti.com/product/DAC8568)
 

 
## Author
 
Fabrizio Benatti – 2018
 
If you use or modify this library, please credit to me and anydream (TurboSPI)
