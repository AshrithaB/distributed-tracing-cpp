# Web UI

React-based web application for visualizing distributed traces.

## Features

- **Trace Search**: Search traces by service, operation, and time range
- **Trace Visualization**: Interactive Gantt chart showing span timeline and hierarchy
- **Span Details**: View detailed span information including tags, logs, and timing
- **Real-time Updates**: Auto-refresh search results with configurable time ranges

## Development

### Prerequisites

- Node.js 18+
- npm

### Setup

```bash
# Install dependencies
npm install

# Start development server (requires query-service running on localhost:16686)
npm run dev

# Build for production
npm run build

# Preview production build
npm run preview
```

The dev server runs on http://localhost:3000 and proxies API requests to http://localhost:16686.

### Project Structure

```
src/
├── api/           # API client and type definitions
├── components/    # React components
│   ├── layout/    # Layout components (Header, Layout)
│   ├── search/    # Search-related components
│   ├── trace/     # Trace visualization components
│   └── shared/    # Shared/reusable components
├── hooks/         # React Query hooks
├── pages/         # Page components
├── utils/         # Utility functions
└── styles/        # Global styles
```

## Docker Deployment

The Web UI is containerized and runs with nginx in production:

```bash
# Build Docker image
docker build -t tracing-web-ui .

# Run container
docker run -p 3000:80 tracing-web-ui
```

Or use docker-compose from the root project:

```bash
# Start all services including web-ui
docker-compose up web-ui

# Access at http://localhost:3000
```

## Technologies

- **React 18**: UI framework
- **TypeScript**: Type safety
- **Vite**: Build tool and dev server
- **React Router**: Client-side routing
- **React Query**: Server state management
- **Recharts**: Chart library for Gantt visualization
- **Tailwind CSS**: Styling
- **nginx**: Production web server
