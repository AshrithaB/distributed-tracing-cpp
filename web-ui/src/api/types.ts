// Enums
export enum SpanKind {
  INTERNAL = 'SPAN_KIND_INTERNAL',
  SERVER = 'SPAN_KIND_SERVER',
  CLIENT = 'SPAN_KIND_CLIENT',
  PRODUCER = 'SPAN_KIND_PRODUCER',
  CONSUMER = 'SPAN_KIND_CONSUMER',
}

export enum StatusCode {
  UNSET = 'STATUS_CODE_UNSET',
  OK = 'STATUS_CODE_OK',
  ERROR = 'STATUS_CODE_ERROR',
}

// Core data structures
export interface KeyValue {
  key: string;
  value: string;
}

export interface LogEntry {
  timestamp: string; // RFC 3339 format
  fields: KeyValue[];
}

export interface Span {
  trace_id: string; // 32-char hex
  span_id: string; // 16-char hex
  parent_span_id?: string; // 16-char hex, optional
  operation_name: string;
  service_name: string;
  kind: SpanKind;
  start_time: string; // RFC 3339 format
  duration_us: number; // microseconds
  status_code: StatusCode;
  status_message?: string;
  tags: KeyValue[];
  logs: LogEntry[];
}

// API response types
export interface TraceResponse {
  trace_id: string;
  spans: Span[];
  total_spans: number;
}

export interface TraceSearchResult {
  trace_id: string;
  service_name: string;
  operation_name: string;
  start_time: string;
  duration_us: number;
  span_count: number;
}

export interface SearchTracesResponse {
  traces: TraceSearchResult[];
  next_page_token?: string;
}

export interface ServicesResponse {
  services: string[];
}

export interface OperationsResponse {
  operations: string[];
}

// Search filter types
export interface SearchFilters {
  service: string;
  operation?: string;
  start_time?: number; // epoch milliseconds
  end_time?: number; // epoch milliseconds
  limit?: number;
  page_token?: string;
}

// Time range presets
export type TimeRangePreset = '1h' | '6h' | '24h' | '7d' | 'custom';

export interface TimeRange {
  start: Date;
  end: Date;
}
