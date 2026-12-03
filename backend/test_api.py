import unittest
import requests
import time

BASE_URL = "http://localhost:8000/api/v1"

class TestBackendAPI(unittest.TestCase):
    def test_health(self):
        res = requests.get(f"{BASE_URL}/health")
        self.assertEqual(res.status_code, 200)
        self.assertEqual(res.json()["status"], "ok")

    def test_create_and_step_simulation(self):
        payload = {
            "objectCount": 100,
            "algorithm": "UniformGrid",
            "seed": 42
        }
        res = requests.post(f"{BASE_URL}/simulations", json=payload)
        self.assertEqual(res.status_code, 200)
        data = res.json()
        self.assertIn("id", data)
        self.assertIn("state", data)
        sim_id = data["id"]
        
        # Test stepping
        step_res = requests.post(f"{BASE_URL}/simulations/{sim_id}/step", json={"dt": 0.016})
        self.assertEqual(step_res.status_code, 200)
        step_data = step_res.json()
        self.assertEqual(step_data["status"], "ok")
        self.assertIn("metrics", step_data)
        self.assertIn("objects", step_data)
        self.assertIn("collisions", step_data)
        
        metrics = step_data["metrics"]
        self.assertIn("actualCollisions", metrics)
        self.assertIn("pairsChecked", metrics)

    def test_invalid_simulation(self):
        # Missing required fields will be handled by Pydantic defaults, so we test an invalid endpoint
        res = requests.post(f"{BASE_URL}/simulations/invalid-id/step", json={"dt": 0.1})
        self.assertEqual(res.status_code, 404)

if __name__ == '__main__':
    unittest.main()
