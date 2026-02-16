import { Span } from '@/api/types';
import { formatDuration, formatTimestamp } from '@/utils/time';
import { copyToClipboard } from '@/utils/format';
import { StatusBadge } from '../shared/StatusBadge';
import { useState } from 'react';

interface SpanDetailModalProps {
  span: Span;
  onClose: () => void;
}

export function SpanDetailModal({ span, onClose }: SpanDetailModalProps) {
  const [copiedField, setCopiedField] = useState<string | null>(null);

  const handleCopy = async (text: string, field: string) => {
    const success = await copyToClipboard(text);
    if (success) {
      setCopiedField(field);
      setTimeout(() => setCopiedField(null), 2000);
    }
  };

  return (
    <div className="fixed inset-0 z-50 overflow-y-auto">
      <div className="flex min-h-screen items-center justify-center p-4">
        {/* Backdrop */}
        <div className="fixed inset-0 bg-black bg-opacity-30" onClick={onClose} />

        {/* Modal */}
        <div className="relative bg-white rounded-lg shadow-xl max-w-3xl w-full max-h-[90vh] overflow-y-auto">
          {/* Header */}
          <div className="sticky top-0 bg-white border-b border-gray-200 px-6 py-4 flex items-center justify-between">
            <h2 className="text-xl font-semibold text-gray-900">Span Details</h2>
            <button
              onClick={onClose}
              className="text-gray-400 hover:text-gray-600 transition-colors"
            >
              <svg className="h-6 w-6" fill="none" viewBox="0 0 24 24" stroke="currentColor">
                <path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M6 18L18 6M6 6l12 12" />
              </svg>
            </button>
          </div>

          {/* Content */}
          <div className="px-6 py-4 space-y-6">
            {/* Basic Info */}
            <div>
              <h3 className="text-lg font-medium text-gray-900 mb-3">Basic Information</h3>
              <dl className="grid grid-cols-2 gap-4">
                <div>
                  <dt className="text-sm font-medium text-gray-500">Operation</dt>
                  <dd className="mt-1 text-sm text-gray-900">{span.operation_name}</dd>
                </div>
                <div>
                  <dt className="text-sm font-medium text-gray-500">Service</dt>
                  <dd className="mt-1 text-sm text-gray-900">{span.service_name}</dd>
                </div>
                <div>
                  <dt className="text-sm font-medium text-gray-500">Span ID</dt>
                  <dd className="mt-1 flex items-center">
                    <span className="text-sm font-mono text-gray-900">{span.span_id}</span>
                    <button
                      onClick={() => handleCopy(span.span_id, 'span_id')}
                      className="ml-2 text-gray-400 hover:text-gray-600"
                    >
                      {copiedField === 'span_id' ? (
                        <svg className="h-4 w-4 text-green-500" fill="none" viewBox="0 0 24 24" stroke="currentColor">
                          <path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M5 13l4 4L19 7" />
                        </svg>
                      ) : (
                        <svg className="h-4 w-4" fill="none" viewBox="0 0 24 24" stroke="currentColor">
                          <path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M8 16H6a2 2 0 01-2-2V6a2 2 0 012-2h8a2 2 0 012 2v2m-6 12h8a2 2 0 002-2v-8a2 2 0 00-2-2h-8a2 2 0 00-2 2v8a2 2 0 002 2z" />
                        </svg>
                      )}
                    </button>
                  </dd>
                </div>
                <div>
                  <dt className="text-sm font-medium text-gray-500">Parent Span ID</dt>
                  <dd className="mt-1 text-sm font-mono text-gray-900">
                    {span.parent_span_id || 'None (root span)'}
                  </dd>
                </div>
                <div>
                  <dt className="text-sm font-medium text-gray-500">Kind</dt>
                  <dd className="mt-1 text-sm text-gray-900">{span.kind.replace('SPAN_KIND_', '')}</dd>
                </div>
                <div>
                  <dt className="text-sm font-medium text-gray-500">Status</dt>
                  <dd className="mt-1">
                    <StatusBadge status={span.status_code} />
                  </dd>
                </div>
                <div>
                  <dt className="text-sm font-medium text-gray-500">Start Time</dt>
                  <dd className="mt-1 text-sm text-gray-900">{formatTimestamp(span.start_time)}</dd>
                </div>
                <div>
                  <dt className="text-sm font-medium text-gray-500">Duration</dt>
                  <dd className="mt-1 text-sm font-semibold text-gray-900">
                    {formatDuration(span.duration_us)}
                  </dd>
                </div>
              </dl>
              {span.status_message && (
                <div className="mt-4">
                  <dt className="text-sm font-medium text-gray-500">Status Message</dt>
                  <dd className="mt-1 text-sm text-red-600">{span.status_message}</dd>
                </div>
              )}
            </div>

            {/* Tags */}
            {span.tags.length > 0 && (
              <div>
                <h3 className="text-lg font-medium text-gray-900 mb-3">Tags</h3>
                <div className="overflow-x-auto">
                  <table className="min-w-full divide-y divide-gray-200">
                    <thead className="bg-gray-50">
                      <tr>
                        <th className="px-4 py-2 text-left text-xs font-medium text-gray-500 uppercase">
                          Key
                        </th>
                        <th className="px-4 py-2 text-left text-xs font-medium text-gray-500 uppercase">
                          Value
                        </th>
                      </tr>
                    </thead>
                    <tbody className="bg-white divide-y divide-gray-200">
                      {span.tags.map((tag, index) => (
                        <tr key={index}>
                          <td className="px-4 py-2 text-sm font-medium text-gray-900">{tag.key}</td>
                          <td className="px-4 py-2 text-sm text-gray-700">{tag.value}</td>
                        </tr>
                      ))}
                    </tbody>
                  </table>
                </div>
              </div>
            )}

            {/* Logs */}
            {span.logs.length > 0 && (
              <div>
                <h3 className="text-lg font-medium text-gray-900 mb-3">Logs</h3>
                <div className="space-y-3">
                  {span.logs.map((log, index) => (
                    <div key={index} className="bg-gray-50 rounded-lg p-3">
                      <div className="text-xs text-gray-500 mb-2">
                        {formatTimestamp(log.timestamp)}
                      </div>
                      <div className="space-y-1">
                        {log.fields.map((field, fieldIndex) => (
                          <div key={fieldIndex} className="text-sm">
                            <span className="font-medium text-gray-700">{field.key}:</span>{' '}
                            <span className="text-gray-900">{field.value}</span>
                          </div>
                        ))}
                      </div>
                    </div>
                  ))}
                </div>
              </div>
            )}
          </div>

          {/* Footer */}
          <div className="sticky bottom-0 bg-gray-50 border-t border-gray-200 px-6 py-4 flex justify-end">
            <button onClick={onClose} className="btn btn-secondary">
              Close
            </button>
          </div>
        </div>
      </div>
    </div>
  );
}
