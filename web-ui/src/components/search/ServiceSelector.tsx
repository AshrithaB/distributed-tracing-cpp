import { useServices } from '@/hooks/useServices';
import { Loading } from '../shared/Loading';
import { ErrorMessage } from '../shared/ErrorMessage';

interface ServiceSelectorProps {
  value: string;
  onChange: (service: string) => void;
}

export function ServiceSelector({ value, onChange }: ServiceSelectorProps) {
  const { data, isLoading, error, refetch } = useServices();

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

  const services = data?.services || [];

  return (
    <div className="w-64">
      <label htmlFor="service" className="block text-sm font-medium text-gray-700 mb-1">
        Service
      </label>
      <select
        id="service"
        value={value}
        onChange={(e) => onChange(e.target.value)}
        className="select"
      >
        <option value="">Select a service</option>
        {services.map((service) => (
          <option key={service} value={service}>
            {service}
          </option>
        ))}
      </select>
    </div>
  );
}
