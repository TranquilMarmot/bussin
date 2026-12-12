// The OneBusAway (OBA) REST API
// https://developer.onebusaway.org/api/where

import { OBA_BASE, OBA_KEY } from "./env";

/**
 * Stop a request after this many seconds. The iOS app has no
 * `XMLHttpRequest.timeout`, so a timer stops the request.
 */
const REQUEST_TIMEOUT_SECONDS = 15;

export interface ObaRoute {
  id: string;
  shortName?: string;
  nullSafeShortName?: string;
  color?: string;
  textColor?: string;
}

export interface ObaReferences {
  routes?: ObaRoute[];
}

export interface ObaStop {
  id: string;
  code?: string;
  name: string;
  direction?: string;
  lat: number;
  lon: number;
  routeIds: string[];
}

export interface ObaArrival {
  routeId: string;
  routeShortName?: string;
  tripId: string;
  tripHeadsign?: string;
  serviceDate: number;
  predicted: boolean;
  predictedArrivalTime: number;
  scheduledArrivalTime: number;
}

export interface StopsForLocation {
  list: ObaStop[];
  references?: ObaReferences;
}

export interface ArrivalsForStop {
  entry: { arrivalsAndDepartures: ObaArrival[] };
  references?: ObaReferences;
}

/**
 * Sends a GET request to OBA_BASE/api/where/<path>.json?<params>&key=OBA_KEY.
 * @param path The API method, with an ID if the method needs one, for example
 *   "stops-for-location" or "arrivals-and-departures-for-stop/1_700". Encode
 *   the ID before you call.
 * @param params The query values, for example { lat: 47.6, lon: -122.3 }.
 * @param callback Gets (error, data). error is a short text for the watch, or
 *   null. data is the "data" field of the response.
 */
export function request<T>(
  path: string,
  params: { [name: string]: string | number },
  callback: (error: string | null, data?: T) => void
) {
  const query = Object.keys(params)
    .map((k) => encodeURIComponent(k) + "=" + encodeURIComponent(params[k]))
    .concat("key=" + encodeURIComponent(OBA_KEY))
    .join("&");

  const xhr = new XMLHttpRequest();
  let done = false;

  const timer = setTimeout(() => {
    finish("Timed out");
    xhr.abort();
  }, REQUEST_TIMEOUT_SECONDS * 1000);

  // Calls the callback one time only. A reply after the timeout does nothing
  function finish(error: string | null, data?: T): void {
    if (done) {
      return;
    }

    done = true;
    clearTimeout(timer);
    callback(error, data);
  }

  xhr.onload = () => {
    if (xhr.status === 429) {
      finish("OneBusAway is busy");
      return;
    }

    let body: { code: number; text?: string; data: T };
    try {
      body = JSON.parse(xhr.responseText);
    } catch (e) {
      finish("Bad response (" + xhr.status + ")");
      return;
    }

    if (body.code !== 200) {
      finish(
        body.code === 429
          ? "OneBusAway is busy"
          : body.text || "Error " + body.code
      );

      return;
    }

    finish(null, body.data);
  };

  xhr.onerror = () => {
    finish("No connection");
  };

  xhr.open("GET", OBA_BASE + "/api/where/" + path + ".json?" + query);

  xhr.send();
}

export function routesById(references?: ObaReferences): {
  [id: string]: ObaRoute;
} {
  const routes: { [id: string]: ObaRoute } = {};

  (references?.routes ?? []).forEach((r) => {
    routes[r.id] = r;
  });

  return routes;
}

export function routeName(route?: ObaRoute): string {
  if (!route) {
    return "";
  }

  if (route.shortName) {
    return route.shortName;
  }

  if (route.nullSafeShortName) {
    return route.nullSafeShortName;
  }

  return "";
}

/** "2B376E" -> 0x2B376E, or -1 when the agency gives no color */
export function parseColor(hex?: string): number {
  return hex && /^[0-9a-f]{6}$/i.test(hex) ? parseInt(hex, 16) : -1;
}
