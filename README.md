BabelFish is a communication library implementing the SRT-BabelFish protocol for embedded systems and robotics. It provides a consistent way for mission control, debugging tools and rover subsystems to exchange data over multiple transports.

## Features
- Message queue and protocol handling for the SRT-BabelFish specification
- Support for multiple physical layers including CAN and UART (hardware and software)
- Easily extensible message handlers for custom module behaviour
- Arduino-compatible and suitable for microcontroller firmware

## Getting Started
1. Add this repository to your Arduino `libraries` folder or include it in your firmware project.
2. Include `BabelFish.h` and the desired transport headers in your source.
3. See the [examples](examples) directory for basic CAN, UART and base firmware sketches.

```cpp
#include <BabelFish.h>
```

## Development
This library targets embedded platforms. A full Arduino or Pico SDK environment is required to compile the sources. The examples are a good starting point for verifying your toolchain.

## Contributing
Pull requests and issues are welcome. Please open a discussion if you plan significant changes so that we can coordinate efforts.

## License
This project is licensed under the [GNU General Public License v3.0](LICENSE).