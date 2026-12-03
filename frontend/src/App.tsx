import { BrowserRouter, Routes, Route } from 'react-router-dom';
import { Layout } from './components/Layout';
import { LiveSimulation } from './pages/LiveSimulation';
import { AlgorithmComparison } from './pages/AlgorithmComparison';

function App() {
  return (
    <BrowserRouter>
      <Routes>
        <Route path="/" element={<Layout />}>
          <Route index element={<LiveSimulation />} />
          <Route path="compare" element={<AlgorithmComparison />} />
        </Route>
      </Routes>
    </BrowserRouter>
  );
}

export default App;
