import { useParams, Link } from 'react-router-dom';
import { useTrace } from '@/hooks/useTraces';
import { Loading } from '@/components/shared/Loading';
import { ErrorMessage } from '@/components/shared/ErrorMessage';
import { TraceHeader } from '@/components/trace/TraceHeader';
import { GanttChart } from '@/components/trace/GanttChart';

export function TraceDetailPage() {
  const { traceId } = useParams<{ traceId: string }>();
  const { data, isLoading, error, refetch } = useTrace(traceId);

  if (isLoading) {
    return <Loading text="Loading trace..." />;
  }

  if (error) {
    return (
      <div className="space-y-4">
        <Link to="/" className="text-primary-600 hover:text-primary-700 text-sm font-medium">
          ← Back to search
        </Link>
        <ErrorMessage error={error as Error} onRetry={() => refetch()} />
      </div>
    );
  }

  if (!data) {
    return (
      <div className="space-y-4">
        <Link to="/" className="text-primary-600 hover:text-primary-700 text-sm font-medium">
          ← Back to search
        </Link>
        <div className="card text-center py-12">
          <p className="text-gray-500">Trace not found</p>
        </div>
      </div>
    );
  }

  return (
    <div className="space-y-6">
      <Link to="/" className="text-primary-600 hover:text-primary-700 text-sm font-medium">
        ← Back to search
      </Link>

      <TraceHeader trace={data} />

      <GanttChart spans={data.spans} />
    </div>
  );
}
