// Phone-side entrypoint

import { Command } from "./protocol";
import * as arrivals from "./arrivals";
import { OBA_BASE } from "./env";
import * as stops from "./stops";

Pebble.addEventListener("ready", () => {
  console.log("PebbleKit JS ready, OBA server: " + OBA_BASE);

  stops.load();
});

Pebble.addEventListener("appmessage", (e) => {
  switch (e.payload.Command) {
    case Command.RefreshStops:
      stops.load();
      break;

    case Command.GetArrivals: {
      const index = Number(e.payload.StopIndex);
      const stopId = stops.idAt(index);

      if (stopId) {
        arrivals.load(stopId, index);
      } else {
        // Phone side restarted and lost stop list
        arrivals.sendStatus(index, "Stop not found", "Back to refresh");
      }

      break;
    }

    default:
      console.log("Unknown message: " + JSON.stringify(e.payload));
  }
});
