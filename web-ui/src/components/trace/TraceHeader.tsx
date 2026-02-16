import { TraceResponse } from '@/api/types';
import { formatDuration, formatTimestamp } from '@/utils/time';
import { copyToClipboard } from '@/utils/format';
import { useState } from 'react';

interface TraceHeaderProps {
  trace: TraceResponse;
}

export function TraceHeader({ trace }: TraceHeaderProps) {
  const [copied, setCopied] = useState(false);

  const handleCopy = async () => {
    const success = await copyToClipboard(trace.trace_id);
    if (success) {
      setCopied(true);
      setTimeout(() => setCopied(false), 2000);
    }
  };

  // Calculate trace duration (max end time - min start time)
  const traceDuration = trace.spans.reduce((max, span) => {
    return Math.max(max, span.duration_us);
  }, 0);

  // Get trace start time (earliest span)
  const traceStartTime = trace.spans.reduce((earliest, span) => {
    return !earliest || span.start_time < earliest ? span.start_time : earliest;
  }, '');

  return (
    <div className="card">
      <div className="flex items-start justify-between">
        <div className="flex-1">
          <h1 className="text-2xl font-bold text-gray-900 mb-4">Trace Details</h1>

          <div className="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-4 gap-4">
            <div>
              <dt className="text-sm font-medium text-gray-500">Trace ID</dt>
              <dd className="mt-1 flex items-center">
                <span className="text-sm font-mono text-gray-900">{trace.trace_id}</span>
                <button
                  onClick={handleCopy}
                  className="ml-2 text-gray-400 hover:text-gray-600"
                  title="Copy trace ID"
                >
                  {copied ? (
                    <svg className="h-4 w-4 text-green-500" fill="none" viewBox="0 0 24 24" stroke="currentColor">
                      <path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M5 13l4 4L19 7" />
                    </svg>
                  ) : (
                    <svg className="h-4 w-4" fill="none" viewBox="0 0 24 24" stroke="currentColor">
                      <path
                        strokeLinecap="round"
                        strokeLinejoin="round"
                        strokeWidth={2}
                        d="M8 16H6a2 2 0 01-2-2V6a2 2 0 012-2h8a2 2 0 012 2v2m-6 12h8a2 2 0 002-2v-8a2 2 0 00-2-2h-8a2 2 0 00-2 2v8a2 2 0 002 2z"
                      />
                    </svg>
                  )}
                </button>
              </dd>
            </div>

            <div>
              <dt className="text-sm font-medium text-gray-500">Start Time</dt>
              <dd className="mt-1 text-sm text-gray-900">{formatTimestamp(traceStartTime)}</dd>
            </div>

            <div>
              <dt className="text-sm font-medium text-gray-500">Duration</dt>
              <dd className="mt-1 text-sm font-semibold text-gray-900">
                {formatDuration(traceDuration)}
              </dd>
            </div>

            <div>
              <dt className="text-sm font-medium text-gray-500">Total Spans</dt>
              <dd className="mt-1 text-sm text-gray-900">{trace.total_spans}</dd>
            </div>
          </div>
        </div>
      </div>
    </div>
  );
}
