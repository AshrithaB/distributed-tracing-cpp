import { useMemo, useState } from 'react';
import { BarChart, Bar, XAxis, YAxis, CartesianGrid, Tooltip, Cell, ResponsiveContainer } from 'recharts';
import { Span } from '@/api/types';
import { formatDuration, getRelativeTimeUs } from '@/utils/time';
import { getServiceColor } from '@/utils/colors';
import { SpanDetailModal } from './SpanDetailModal';

interface SpanNode {
  span: Span;
  children: SpanNode[];
  depth: number;
}

interface GanttChartProps {
  spans: Span[];
}

export function GanttChart({ spans }: GanttChartProps) {
  const [selectedSpan, setSelectedSpan] = useState<Span | null>(null);

  // Build span tree and calculate positions
  const chartData = useMemo(() => {
    if (spans.length === 0) return [];

    // Find trace start time (earliest span)
    const traceStartTime = spans.reduce((earliest, span) => {
      return !earliest || span.start_time < earliest ? span.start_time : earliest;
    }, '');

    // Build span hierarchy
    const spanMap = new Map<string, SpanNode>();
    const rootSpans: SpanNode[] = [];

    // Create nodes
    spans.forEach((span) => {
      spanMap.set(span.span_id, {
        span,
        children: [],
        depth: 0,
      });
    });

    // Build tree structure
    spans.forEach((span) => {
      const node = spanMap.get(span.span_id)!;
      if (span.parent_span_id) {
        const parent = spanMap.get(span.parent_span_id);
        if (parent) {
          parent.children.push(node);
        } else {
          // Parent not found, treat as root
          rootSpans.push(node);
        }
      } else {
        rootSpans.push(node);
      }
    });

    // Calculate depths recursively
    const calculateDepth = (node: SpanNode, depth: number) => {
      node.depth = depth;
      node.children.forEach((child) => calculateDepth(child, depth + 1));
    };

    rootSpans.forEach((root) => calculateDepth(root, 0));

    // Flatten tree in depth-first order for display
    const flattenedSpans: Array<{
      name: string;
      start: number;
      duration: number;
      service: string;
      depth: number;
      span: Span;
    }> = [];

    const flatten = (node: SpanNode) => {
      const relativeStart = getRelativeTimeUs(node.span.start_time, traceStartTime);

      flattenedSpans.push({
        name: `${'  '.repeat(node.depth)}${node.span.operation_name}`,
        start: relativeStart / 1000, // Convert to milliseconds for display
        duration: node.span.duration_us / 1000, // Convert to milliseconds
        service: node.span.service_name,
        depth: node.depth,
        span: node.span,
      });

      // Sort children by start time
      node.children.sort((a, b) => a.span.start_time.localeCompare(b.span.start_time));
      node.children.forEach(flatten);
    };

    rootSpans.forEach(flatten);

    return flattenedSpans;
  }, [spans]);

  if (chartData.length === 0) {
    return (
      <div className="card text-center py-12">
        <p className="text-gray-500">No spans to display</p>
      </div>
    );
  }

  // Calculate max time for x-axis
  const maxTime = Math.max(...chartData.map((d) => d.start + d.duration));

  return (
    <>
      <div className="card">
        <h2 className="text-lg font-semibold text-gray-900 mb-4">Trace Timeline</h2>
        <div className="overflow-x-auto">
          <ResponsiveContainer width="100%" height={Math.max(400, chartData.length * 40)}>
            <BarChart
              data={chartData}
              layout="vertical"
              margin={{ top: 20, right: 30, left: 200, bottom: 20 }}
            >
              <CartesianGrid strokeDasharray="3 3" horizontal={false} />
              <XAxis
                type="number"
                domain={[0, maxTime]}
                tickFormatter={(value) => formatDuration(value * 1000)}
                label={{ value: 'Duration', position: 'bottom' }}
              />
              <YAxis
                type="category"
                dataKey="name"
                width={180}
                tick={{ fontSize: 12 }}
              />
              <Tooltip
                content={({ active, payload }) => {
                  if (active && payload && payload.length > 0) {
                    const data = payload[0].payload;
                    return (
                      <div className="bg-white border border-gray-200 rounded-lg shadow-lg p-3">
                        <p className="font-medium text-gray-900">{data.span.operation_name}</p>
                        <p className="text-sm text-gray-600">Service: {data.service}</p>
                        <p className="text-sm text-gray-600">
                          Duration: {formatDuration(data.duration * 1000)}
                        </p>
                        <p className="text-sm text-gray-600">
                          Start: {formatDuration(data.start * 1000)}
                        </p>
                        <p className="text-xs text-gray-500 mt-1">Click to view details</p>
                      </div>
                    );
                  }
                  return null;
                }}
              />
              <Bar
                dataKey="duration"
                onClick={(data) => setSelectedSpan(data.span)}
                cursor="pointer"
              >
                {chartData.map((entry, index) => (
                  <Cell key={`cell-${index}`} fill={getServiceColor(entry.service)} />
                ))}
              </Bar>
            </BarChart>
          </ResponsiveContainer>
        </div>

        {/* Legend */}
        <div className="mt-4 pt-4 border-t border-gray-200">
          <h3 className="text-sm font-medium text-gray-700 mb-2">Services</h3>
          <div className="flex flex-wrap gap-3">
            {Array.from(new Set(chartData.map((d) => d.service))).map((service) => (
              <div key={service} className="flex items-center">
                <div
                  className="w-4 h-4 rounded mr-2"
                  style={{ backgroundColor: getServiceColor(service) }}
                />
                <span className="text-sm text-gray-600">{service}</span>
              </div>
            ))}
          </div>
        </div>
      </div>

      {selectedSpan && (
        <SpanDetailModal span={selectedSpan} onClose={() => setSelectedSpan(null)} />
      )}
    </>
  );
}
