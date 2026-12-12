// Must match src/c/protocol.h

export const MAX_STOPS = 10;
export const MAX_GROUPS = 12;
export const MAX_CHIPS = 3;

/** Size of text buffer on the watch in bytes with the 0 at the end */
export const TEXT_LENGTH = 48;

/** Size of a route name buffer on the watch in bytes with the 0 at the end */
export const ROUTE_LENGTH = 12;

/** watch -> phone */
export const enum Command {
  RefreshStops = 1,

  /**
   * Message contains:
   * - StopIndex
   */
  GetArrivals = 2,
}

/** phone -> watch */
export const enum MessageType {
  /**
   * Message contains:
   * - Index
   * - Count
   * - Title (name of the stop)
   * - Subtitle (stop details)
   * - Info (header)
   */
  Stop = 1,

  /**
   * Message contains:
   * - StopIndex
   * - Index
   * - Count
   * - Route
   * - Title (destination aka headsign)
   * - RouteColor
   * - RouteTextColor
   * - ArrivalCount
   * - Time[3]
   * - Scheduled[3]
   * - Predicted[3]
   */
  Group = 2,

  /**
   * Message contains:
   * - Title
   * - Subtitle
   */
  StopsStatus = 3,

  /**
   * Message contains:
   * - StopIndex
   * - Title
   * - Subtitle
   */
  ArrivalsStatus = 4,
}
