/**
 * These are defined under `messageKeys` in `package.json`
 * SDK defines these at build time.
 *
 * For arrays like `Time[3]`, `Time` here is the first index and then
 * `Time + 1`, `Time + 2` are the next two.
 */
interface MessageKeys {
  Command: number;
  StopIndex: number;
  MessageType: number;
  Index: number;
  Count: number;
  Title: number;
  Subtitle: number;
  Info: number;
  Route: number;
  RouteColor: number;
  RouteTextColor: number;
  ArrivalCount: number;
  Time: number;
  Scheduled: number;
  Predicted: number;
}

declare module "message_keys" {
  const keys: MessageKeys;
  export = keys;
}

interface PebbleAppMessageEvent {
  payload: { [K in keyof MessageKeys]?: string | number };
}

interface PebbleWatchInfo {
  platform: string;
  model: string;
  language: string;
}

interface PebbleSendError {
  data: { transactionId: number };
  error?: { message: string };
}

interface PebbleGlobal {
  addEventListener(type: "ready", callback: () => void): void;

  addEventListener(
    type: "appmessage",
    callback: (e: PebbleAppMessageEvent) => void
  ): void;

  sendAppMessage(
    message: { [key: number]: string | number },
    onSuccess?: () => void,
    onFailure?: (e: PebbleSendError) => void
  ): number;

  getActiveWatchInfo(): PebbleWatchInfo | null;
}

declare const Pebble: PebbleGlobal;
