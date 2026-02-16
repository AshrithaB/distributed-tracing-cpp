import { useOperations } from '@/hooks/useOperations';
import { Loading } from '../shared/Loading';
import { ErrorMessage } from '../shared/ErrorMessage';

interface OperationSelectorProps {
  service: string | null;
  value: string;
  onChange: (operation: string) => void;
}

export function OperationSelector({ service, value, onChange }: OperationSelectorProps) {
  const { data, isLoading, error, refetch } = useOperations(service);

  if (!service) {
    return (
      <div className="w-64">
        <label htmlFor="operation" className="block text-sm font-medium text-gray-400 mb-1">
          Operation
        </label>
        <select id="operation" disabled className="select opacity-50 cursor-not-allowed">
          <option>Select a service first</option>
        </select>
      </div>
    );
  }

  if (isLoading) {
    return (
      <div className="w-64">
        <Loading size="sm" />
      </div>
    );
  }

  if (error) {
    return <ErrorMessage error={error as Error} onRetry={() => refetch()} />;
  }

  const operations = data?.operations || [];

  return (
    <div className="w-64">
      <label htmlFor="operation" className="block text-sm font-medium text-gray-700 mb-1">
        Operation (optional)
      </label>
      <select
        id="operation"
        value={value}
        onChange={(e) => onChange(e.target.value)}
        className="select"
      >
        <option value="">All operations</option>
        {operations.map((operation) => (
          <option key={operation} value={operation}>
            {operation}
          </option>
        ))}
      </select>
    </div>
  );
}
