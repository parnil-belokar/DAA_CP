import { NavLink, Outlet } from 'react-router-dom';
import { Activity } from 'lucide-react';

export function Layout() {
  return (
    <div className="layout-container">
      <nav className="navbar">
        <div className="navbar-brand">
          <Activity size={24} color="var(--accent-primary)" />
          Adaptive Engine
        </div>
        
        <div className="navbar-links">
          <NavLink to="/" className={({ isActive }) => `nav-link ${isActive ? 'active' : ''}`}>
            Live Simulation
          </NavLink>
          <NavLink to="/compare" className={({ isActive }) => `nav-link ${isActive ? 'active' : ''}`}>
            Algorithm Comparison
          </NavLink>
        </div>
      </nav>

      <main className="main-content">
        <Outlet />
      </main>
    </div>
  );
}

