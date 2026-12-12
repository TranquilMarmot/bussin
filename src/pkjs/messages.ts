// Sends AppMessages to the watch.
// The watch accepts one message at a time, so messages wait in a queue.

import { MessageType, TEXT_LENGTH } from "./protocol";
import * as keys from "message_keys";

/**
 * AppMessage for Pebble.sendAppMessage().
 * Each key is a key number from the "message_keys" module.
 */
export interface Message {
  [key: number]: string | number;
}

/**
 * A list of rows, or one status.
 *
 * If a row fails, the rest of its list is useless
 * because the watch shows a list only after all of its rows arrive.
 */
interface Batch {
  /** The message to send in place of the rest of the list */
  fallback: Message | null;
}

interface Entry {
  msg: Message;
  batch: Batch;
}

let queue: Entry[] = [];
let inFlight: Entry | null = null;
let retries = 0;

/**
 * Removes the rest of the batch of a failed message from the queue.
 * Then the fallback of the batch goes first in the queue.
 */
function abandon(entry: Entry): void {
  queue = queue.filter((e) => e.batch !== entry.batch);

  const fallback = entry.batch.fallback;
  if (fallback) {
    queue.unshift({ msg: fallback, batch: { fallback: null } });
  }
}

function sendNextMessage(): void {
  if (inFlight) {
    return;
  }

  const entry = queue.shift();
  if (!entry) {
    return;
  }

  inFlight = entry;

  Pebble.sendAppMessage(
    entry.msg,
    () => {
      inFlight = null;
      retries = 0;
      sendNextMessage();
    },
    (e) => {
      console.log("AppMessage failed: " + JSON.stringify(e));
      if (retries < 3) {
        retries++;
        queue.unshift(entry);
      } else {
        retries = 0;
        abandon(entry);
      }

      inFlight = null;
      setTimeout(sendNextMessage, 200);
    }
  );
}

/**
 * Removes the queued messages of `types`
 *
 * @param fallback The message that the queue sends in place of the rest of
 *   the batch if a message of the batch fails.
 */
export function replace(
  types: MessageType[],
  msgs: Message[],
  fallback?: Message
): void {
  queue = queue.filter(
    (e) => types.indexOf(e.msg[keys.MessageType] as MessageType) === -1
  );

  const batch: Batch = { fallback: fallback ?? null };
  msgs.forEach((msg) => {
    queue.push({ msg, batch });
  });

  sendNextMessage();
}

/** message() sets MessageType itself */
export type Field = Exclude<keyof MessageKeys, "MessageType">;

export function message(
  type: MessageType,
  fields: { [name in Field]?: string | number }
): Message {
  const msg: Message = {};

  msg[keys.MessageType] = type;

  (Object.keys(fields) as Field[]).forEach((name) => {
    const value = fields[name];
    if (value !== undefined) {
      msg[keys[name]] = value;
    }
  });

  return msg;
}

/**
 * The length in UTF-8 of one UTF-16 code unit that is not part of a pair.
 * A lone surrogate becomes U+FFFD, which is 3 bytes.
 */
function utf8Bytes(code: number): number {
  return code < 0x80 ? 1 : code < 0x800 ? 2 : 3;
}

/**
 * Cuts text to fit a watch buffer of `size` bytes with the 0 at the end.
 *
 * The watch keeps UTF-8 so the limit is in bytes, not in characters.
 */
export function clip(text: string | undefined, size?: number): string {
  const s = text ?? "";
  const max = (size ?? TEXT_LENGTH) - 1;

  // "\u2026" is 3 bytes
  const ellipsis = 3;

  let bytes = 0;

  // The length of the longest start that leaves space for "..."
  let fit = 0;

  for (let i = 0; i < s.length; i++) {
    const code = s.charCodeAt(i);

    // Do not cut between the two halves of a surrogate pair
    const pair = code >= 0xd800 && code <= 0xdbff && i + 1 < s.length;
    const n = pair ? 4 : utf8Bytes(code);

    if (bytes + n > max) {
      return s.substring(0, fit) + "\u2026";
    }

    bytes += n;
    if (pair) {
      i++;
    }

    if (bytes <= max - ellipsis) {
      fit = i + 1;
    }
  }

  return s;
}
