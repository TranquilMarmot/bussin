// Gets the arrivals for one stop and groups them by route and name.
// Then it sends the groups to the watch, one message for each group.

import { MAX_CHIPS, MAX_GROUPS, MessageType, ROUTE_LENGTH } from "./protocol";
import * as messages from "./messages";
import * as oba from "./oba";
import * as keys from "message_keys";

interface Arrival {
  /**
   * Predicted time when known, else the scheduled time.
   * Milliseconds since the epoch.
   */
  time: number;

  /** Scheduled time in milliseconds since the epoch */
  scheduled: number;

  /** False when only the schedule is known */
  predicted: boolean;
}

/** All upcoming arrivals of one route and destination at a stop */
interface RouteGroup {
  route: string;

  /** The trip headsign from OneBusAway: where the bus goes */
  destination: string;

  /** The agency color as 0xRRGGBB, or -1 when the agency gives no color */
  color: number;

  /** The agency text color as 0xRRGGBB, or -1 when the agency gives none */
  textColor: number;

  arrivals: Arrival[];
}

/** Show the buses that left up to this many minutes ago */
const MINUTES_BEFORE = 5;

/** Show the buses that arrive in this many minutes */
const MINUTES_AFTER = 60;

let generation = 0;

/** A new list replaces the queued messages of these types */
const LIST_TYPES = [MessageType.Group, MessageType.ArrivalsStatus];

function statusMessage(
  stop: number,
  title: string,
  subtitle: string
): messages.Message {
  return messages.message(MessageType.ArrivalsStatus, {
    StopIndex: stop,
    Title: messages.clip(title),
    Subtitle: messages.clip(subtitle),
  });
}

export function sendStatus(
  stop: number,
  title: string,
  subtitle: string
): void {
  messages.replace(LIST_TYPES, [statusMessage(stop, title, subtitle)]);
}

function compareStrings(a: string, b: string): number {
  return a < b ? -1 : a > b ? 1 : 0;
}

/** Sorts numbers in number order (8, 10, 131), then names (C Line, H Line) */
function compareRouteNames(a: string, b: string): number {
  const numberA = parseInt(a, 10);
  const numberB = parseInt(b, 10);

  if (!isNaN(numberA) && !isNaN(numberB) && numberA !== numberB) {
    return numberA - numberB;
  }

  if (isNaN(numberA) !== isNaN(numberB)) {
    return isNaN(numberA) ? 1 : -1;
  }

  return compareStrings(a, b);
}

function groupArrivals(data: oba.ArrivalsForStop): RouteGroup[] {
  const routes = oba.routesById(data.references);
  const now = Date.now();
  const groups: { [key: string]: RouteGroup } = {};
  const seenTrips: { [trip: string]: boolean } = {};

  data.entry.arrivalsAndDepartures.forEach((a) => {
    // OBA can list the same trip two times,
    // for example at a stop that the trip visits two times.
    const trip = a.tripId + "/" + a.serviceDate;

    if (seenTrips[trip]) {
      return;
    }

    seenTrips[trip] = true;

    const predicted = !!(a.predicted && a.predictedArrivalTime);
    const time = predicted ? a.predictedArrivalTime : a.scheduledArrivalTime;
    if (time < now - MINUTES_BEFORE * 60000) {
      return;
    }

    const route = routes[a.routeId];
    const destination = a.tripHeadsign || "";
    const key = a.routeId + "|" + destination;

    if (!groups[key]) {
      groups[key] = {
        route: a.routeShortName || oba.routeName(route) || "?",
        destination,
        color: oba.parseColor(route?.color),
        textColor: oba.parseColor(route?.textColor),
        arrivals: [],
      };
    }

    const arrival: Arrival = {
      time,
      scheduled: a.scheduledArrivalTime,
      predicted,
    };

    groups[key].arrivals.push(arrival);
  });

  return Object.keys(groups)
    .map((key) => {
      const group = groups[key];

      group.arrivals.sort((x, y) => x.time - y.time);
      group.arrivals = group.arrivals.slice(0, MAX_CHIPS);

      return group;
    })
    .sort(
      (x, y) =>
        compareRouteNames(x.route, y.route) ||
        compareStrings(x.destination, y.destination)
    )
    .slice(0, MAX_GROUPS);
}

function sendGroups(stop: number, groups: RouteGroup[]): void {
  const msgs = groups.map((g, i) => {
    const msg = messages.message(MessageType.Group, {
      StopIndex: stop,
      Index: i,
      Count: groups.length,
      Route: messages.clip(g.route, ROUTE_LENGTH),
      Title: messages.clip(g.destination),
      RouteColor: g.color,
      RouteTextColor: g.textColor,
      ArrivalCount: g.arrivals.length,
    });

    g.arrivals.forEach((a, j) => {
      msg[keys.Time + j] = Math.round(a.time / 1000);
      msg[keys.Scheduled + j] = Math.round(a.scheduled / 1000);
      msg[keys.Predicted + j] = a.predicted ? 1 : 0;
    });

    return msg;
  });

  messages.replace(
    LIST_TYPES,
    msgs,
    statusMessage(stop, "Send failed", "Select to retry")
  );
}

/** @param stop The row on the watch */
export function load(stopId: string, stop: number): void {
  const current = ++generation;
  const path = "arrivals-and-departures-for-stop/" + encodeURIComponent(stopId);
  const params = { minutesBefore: MINUTES_BEFORE, minutesAfter: MINUTES_AFTER };

  oba.request<oba.ArrivalsForStop>(path, params, (err, data) => {
    if (current !== generation) {
      return;
    }

    if (err || !data) {
      sendStatus(stop, err || "No data", "Select to retry");
      return;
    }

    const groups = groupArrivals(data);
    if (groups.length === 0) {
      sendStatus(stop, "No buses soon", "Select to refresh");
      return;
    }

    sendGroups(stop, groups);
  });
}
