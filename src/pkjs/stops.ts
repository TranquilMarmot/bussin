// Finds the stops near the phone and sends them to the watch

import { MAX_STOPS, MessageType } from "./protocol";
import * as messages from "./messages";
import * as oba from "./oba";

const STOP_RADIUS_METERS = 400;
const EARTH_RADIUS_METERS = 6371000;
const FEET_PER_METER = 3.28084;
const FEET_PER_MILE = 5280;

type NearbyStop = oba.ObaStop & {
  /** Distance from the phone, in meters */
  distance: number;

  /** Short names of the routes that stop here */
  routes: string[];
};

/** A new list replaces the queued messages of these types */
const LIST_TYPES = [MessageType.Stop, MessageType.StopsStatus];

let stops: NearbyStop[] = [];

let generation = 0;

function distanceMeters(
  lat1: number,
  lon1: number,
  lat2: number,
  lon2: number
): number {
  const radiansPerDegree = Math.PI / 180;
  const dLat = (lat2 - lat1) * radiansPerDegree;
  const dLon = (lon2 - lon1) * radiansPerDegree;

  const a =
    Math.sin(dLat / 2) * Math.sin(dLat / 2) +
    Math.cos(lat1 * radiansPerDegree) *
      Math.cos(lat2 * radiansPerDegree) *
      Math.sin(dLon / 2) *
      Math.sin(dLon / 2);

  return EARTH_RADIUS_METERS * 2 * Math.atan2(Math.sqrt(a), Math.sqrt(1 - a));
}

function usesImperial(): boolean {
  const watch = Pebble.getActiveWatchInfo();

  return !watch?.language || watch.language === "en_US";
}

function formatDistance(meters: number): string {
  if (usesImperial()) {
    const feet = meters * FEET_PER_METER;
    return feet < 1000
      ? Math.round(feet / 10) * 10 + " ft"
      : (feet / FEET_PER_MILE).toFixed(1) + " mi";
  }

  return meters < 1000
    ? Math.round(meters / 10) * 10 + " m"
    : (meters / 1000).toFixed(1) + " km";
}

const DIRECTION_NAMES: { [direction: string]: string } = {
  N: "Northbound",
  S: "Southbound",
  E: "Eastbound",
  W: "Westbound",
  NE: "Northeast bound",
  NW: "Northwest bound",
  SE: "Southeast bound",
  SW: "Southwest bound",
};

function joinParts(parts: (string | undefined)[]): string {
  return parts.filter((part) => !!part).join(" \u00b7 ");
}

/** "Stop # 13270 · Southbound" */
function stopInfo(s: NearbyStop): string {
  const direction = s.direction
    ? DIRECTION_NAMES[s.direction] || s.direction
    : "";

  return joinParts([s.code ? "Stop # " + s.code : "", direction]);
}

function sendStops(): void {
  const msgs = stops.map((s, i) => {
    // s.direction is the direction that buses travel at the stop.
    // It comes first because two stops can have the same name.
    // The distance comes last because the list is already in order of distance.
    const detail = joinParts([
      s.direction,
      s.routes.join(", "),
      formatDistance(s.distance),
    ]);

    return messages.message(MessageType.Stop, {
      Index: i,
      Count: stops.length,
      Title: messages.clip(s.name),
      Subtitle: messages.clip(detail),
      Info: messages.clip(stopInfo(s)),
    });
  });

  messages.replace(
    LIST_TYPES,
    msgs,
    statusMessage("Send failed", "Select to retry")
  );
}

function statusMessage(title: string, subtitle?: string): messages.Message {
  return messages.message(MessageType.StopsStatus, {
    Title: messages.clip(title),
    Subtitle: messages.clip(subtitle),
  });
}

function sendStatus(title: string, subtitle?: string): void {
  messages.replace(LIST_TYPES, [statusMessage(title, subtitle)]);
}

function parseStops(
  data: oba.StopsForLocation,
  lat: number,
  lon: number
): NearbyStop[] {
  const routes = oba.routesById(data.references);
  return data.list
    .map((s): NearbyStop => {
      const names: string[] = [];

      s.routeIds.forEach((id) => {
        const name = oba.routeName(routes[id]);

        if (name && names.indexOf(name) === -1) {
          names.push(name);
        }
      });

      return {
        ...s,
        distance: distanceMeters(lat, lon, s.lat, s.lon),
        routes: names,
      };
    })
    .sort((a, b) => a.distance - b.distance)
    .slice(0, MAX_STOPS);
}

export function load(): void {
  const current = ++generation;
  sendStatus("Locating...");

  navigator.geolocation.getCurrentPosition(
    (pos) => {
      if (current !== generation) {
        return;
      }

      const lat = pos.coords.latitude;
      const lon = pos.coords.longitude;

      console.log("Location: " + lat + ", " + lon);
      sendStatus("Finding stops...");

      const params = { lat, lon, radius: STOP_RADIUS_METERS };
      oba.request<oba.StopsForLocation>(
        "stops-for-location",
        params,
        (err, data) => {
          if (current !== generation) {
            return;
          }

          if (err || !data) {
            sendStatus(err || "No data", "Select to retry");
            return;
          }

          stops = parseStops(data, lat, lon);
          if (stops.length === 0) {
            sendStatus("No stops nearby", "Select to retry");
            return;
          }

          sendStops();
        }
      );
    },
    (err) => {
      if (current !== generation) {
        return;
      }

      // On the Pebble iOS app err.code is always 1, so log the message too
      console.log("Location error (" + err.code + "): " + err.message);
      sendStatus("No location", "Select to retry");
    },
    {
      enableHighAccuracy: true,
      maximumAge: 30000,
      timeout: 15000,
    }
  );
}

/** index is the row in the stop list on the watch */
export function idAt(index: number): string | undefined {
  return stops[index]?.id;
}
