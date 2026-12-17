# Bussin - OneBusAway Pebble App

![App icon](./screenshots/icon-144.png)

Bussin is a [OneBusAway](https://opentransitsoftwarefoundation.org/onebusaway/) client for the Pebble smartwatch.

It currently targets the Pebble Time 2 and the Pebble Round 2.

Currently, only Seattle is supported. In theory many transit hubs support the same API, so more cities may be added in the future.

|              | Pebble Time 2                                                          | Pebble Round 2                                                           |
| ------------ | ---------------------------------------------------------------------- | ------------------------------------------------------------------------ |
| **Stops**    | ![Pebble Time 2 Stops screenshot](./screenshots/time2-stops.png)       | ![Pebble Round 2 Stops screenshot](./screenshots/round2-stops.png)       |
| **Arrivals** | ![Pebble Time 2 Arrivals screenshot](./screenshots/time2-arrivals.png) | ![Pebble Round 2 Arrivals screenshot](./screenshots/round2-arrivals.png) |

## Installing

[Available on the Pebble App Store](https://apps.repebble.com/) (TODO put the actual link here lol)

## Usage

When the app starts up, it will use your current location as provided by your phone to find the closest bus stops.

Bus stops will be listed in order of how close they are to your location.

Use the up/down buttons to scroll to a stop, and the select button to see the next few times that a bus will get there.

Press the select button again while looking at a stop and the data will be refreshed.

Data is also automatically refreshed every 2 minutes while looking at a stop. After 10 minutes, automatic refreshes will stop to save battery in case you accidentally leave the app open. Pressing any button will restart the timer.

When looking at a stop:

- Large number is how long until the bus gets there
  - Small number is time it's expected
  - Times are crossed out with new times when a bus is early or late
- Times are color-coded
  - Green: Bus is on time
  - Blue: Bus is late
  - Red: Bus is early
  - Gray: Schedule only, no live data

## Development

- Clone the repo
- Install [mise](https://mise.jdx.dev/)
- Run `mise trust` to trust the folder then `mise install` to install dependencies
  - This will also install `npm` dependencies and the Pebble SDK
- `cp .env.example .env`
  - **NOTE:** The default token of `TEST` here is severely rate-limited
  - [The API key from the original OneBusAway Pebble app](https://github.com/OneBusAway/onebusaway-pebbletime/blob/23e3cce5936f4623631ad4dc35186ef0833be36e/src/js/app.js#L18-L20) can probably still be used, or you can email `oba_api_key@soundtransit.org` to get your own
- `mise run time2` and `mise run round2` will launch the emulator and install the app
  - `pebble install --phone <phone IP>` can be used to test on a real watch
- `mise run format` will format all C and TypeScript code

### Project layout

- `src/c`: Code that runs on the Pebble watch itself
  - This uses the built-in UI Pebble API graphics commands for drawing things: https://developer.repebble.com/docs/c/Graphics/
  - Also, `StatusBarLayer` and `MenuLayer`: https://developer.repebble.com/docs/c/User_Interface/Layers/
- `src/pkjs`: TypeScript code that runs on the phone
  - This is transpiled down to JavaScript
  - Mostly, this just gets messages from the watch, fetches data from the API, and then sends that data back to the watch
- [`src/c/protocol.h`](src/c/protocol.h) and [`src/pkjs/protocol.ts`](src/pkjs/protocol.ts) must stay in sync

### Inspiration

- The original [onebusaway-pebbletime](https://github.com/OneBusAway/onebusaway-pebbletime) app
- [BusGoodCarBad](https://github.com/MayaTelLabs/BusGoodCarBad), another Pebble app that has not been updated for newer models
- The newer (as of 2026) redesign of the OneBusAway Android app, which I basically copied as much as I could here
