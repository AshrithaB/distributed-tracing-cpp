import { format, parseISO } from 'date-fns';

/**
 * Parse RFC 3339 timestamp string to Date object
 */
export function parseRFC3339(timestamp: string): Date {
  return parseISO(timestamp);
}

/**
 * Format duration in microseconds to human-readable string
 */
export function formatDuration(durationUs: number): string {
  if (durationUs < 1000) {
    return `${durationUs}μs`;
  } else if (durationUs < 1000000) {
    const ms = durationUs / 1000;
    return `${ms.toFixed(ms < 10 ? 2 : 1)}ms`;
  } else if (durationUs < 60000000) {
    const s = durationUs / 1000000;
    return `${s.toFixed(s < 10 ? 2 : 1)}s`;
  } else {
    const min = durationUs / 60000000;
    return `${min.toFixed(2)}min`;
  }
}

/**
 * Convert Date to epoch milliseconds
 */
export function toEpochMs(date: Date): number {
  return date.getTime();
}

/**
 * Format Date to display string
 */
export function formatDateTime(date: Date): string {
  return format(date, 'yyyy-MM-dd HH:mm:ss');
}

/**
 * Format timestamp string to display string
 */
export function formatTimestamp(timestamp: string): string {
  return formatDateTime(parseRFC3339(timestamp));
}

/**
 * Get relative time offset in microseconds from trace start
 */
export function getRelativeTimeUs(spanStart: string, traceStart: string): number {
  const spanTime = parseRFC3339(spanStart).getTime();
  const traceTime = parseRFC3339(traceStart).getTime();
  return (spanTime - traceTime) * 1000; // Convert ms to μs
}

/**
 * Calculate time range presets
 */
export function getTimeRangePreset(preset: string): { start: Date; end: Date } {
  const end = new Date();
  const start = new Date();

  switch (preset) {
    case '1h':
      start.setHours(start.getHours() - 1);
      break;
    case '6h':
      start.setHours(start.getHours() - 6);
      break;
    case '24h':
      start.setHours(start.getHours() - 24);
      break;
    case '7d':
      start.setDate(start.getDate() - 7);
      break;
    default:
      start.setHours(start.getHours() - 1); // Default to 1h
  }

  return { start, end };
}
