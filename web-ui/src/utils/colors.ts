/**
 * Predefined color palette for services
 */
const SERVICE_COLORS = [
  '#3b82f6', // blue
  '#10b981', // green
  '#f59e0b', // amber
  '#ef4444', // red
  '#8b5cf6', // violet
  '#ec4899', // pink
  '#06b6d4', // cyan
  '#f97316', // orange
  '#6366f1', // indigo
  '#14b8a6', // teal
  '#a855f7', // purple
  '#84cc16', // lime
];

/**
 * Simple hash function for strings
 */
function hashString(str: string): number {
  let hash = 0;
  for (let i = 0; i < str.length; i++) {
    const char = str.charCodeAt(i);
    hash = (hash << 5) - hash + char;
    hash = hash & hash; // Convert to 32-bit integer
  }
  return Math.abs(hash);
}

/**
 * Get consistent color for a service name
 */
export function getServiceColor(serviceName: string): string {
  const hash = hashString(serviceName);
  const index = hash % SERVICE_COLORS.length;
  return SERVICE_COLORS[index];
}

/**
 * Get status color based on span status code
 */
export function getStatusColor(statusCode: string): string {
  switch (statusCode) {
    case 'STATUS_CODE_OK':
      return '#10b981'; // green
    case 'STATUS_CODE_ERROR':
      return '#ef4444'; // red
    default:
      return '#6b7280'; // gray
  }
}

/**
 * Get lighter version of color for backgrounds
 */
export function lightenColor(color: string, opacity: number = 0.1): string {
  // Convert hex to RGB and add opacity
  const r = parseInt(color.slice(1, 3), 16);
  const g = parseInt(color.slice(3, 5), 16);
  const b = parseInt(color.slice(5, 7), 16);
  return `rgba(${r}, ${g}, ${b}, ${opacity})`;
}
