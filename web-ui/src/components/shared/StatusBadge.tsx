import { StatusCode } from '@/api/types';
import clsx from 'clsx';

interface StatusBadgeProps {
  status: StatusCode;
}

export function StatusBadge({ status }: StatusBadgeProps) {
  const getStatusStyle = () => {
    switch (status) {
      case StatusCode.OK:
        return {
          bg: 'bg-green-100',
          text: 'text-green-800',
          label: 'OK',
        };
      case StatusCode.ERROR:
        return {
          bg: 'bg-red-100',
          text: 'text-red-800',
          label: 'ERROR',
        };
      default:
        return {
          bg: 'bg-gray-100',
          text: 'text-gray-800',
          label: 'UNSET',
        };
    }
  };

  const style = getStatusStyle();

  return (
    <span
      className={clsx(
        'inline-flex items-center px-2.5 py-0.5 rounded-full text-xs font-medium',
        style.bg,
        style.text
      )}
    >
      {style.label}
    </span>
  );
}
