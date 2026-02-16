/**
 * Format trace ID for display (show first 8 and last 8 chars)
 */
export function formatTraceId(traceId: string): string {
  if (traceId.length <= 16) {
    return traceId;
  }
  return `${traceId.substring(0, 8)}...${traceId.substring(traceId.length - 8)}`;
}

/**
 * Format span ID for display (show first 6 and last 6 chars)
 */
export function formatSpanId(spanId: string): string {
  if (spanId.length <= 12) {
    return spanId;
  }
  return `${spanId.substring(0, 6)}...${spanId.substring(spanId.length - 6)}`;
}

/**
 * Truncate string with ellipsis
 */
export function truncate(str: string, maxLength: number): string {
  if (str.length <= maxLength) {
    return str;
  }
  return `${str.substring(0, maxLength - 3)}...`;
}

/**
 * Copy text to clipboard
 */
export async function copyToClipboard(text: string): Promise<boolean> {
  try {
    await navigator.clipboard.writeText(text);
    return true;
  } catch (err) {
    console.error('Failed to copy to clipboard:', err);
    return false;
  }
}
