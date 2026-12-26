#!/usr/bin/env python3
"""Fail-closed CI gates for factory-C6 integration. No hardware is simulated."""
import argparse
from pathlib import Path

root = Path(__file__).resolve().parents[3]
parser = argparse.ArgumentParser()
parser.add_argument('stage', choices=('detect', 'wifi', 'ble'))
args = parser.parse_args()

required = {
    'detect': [
        ('components/coproc/coproc.c', 'coproc_identify'),
        ('components/coproc/include/coproc_protocol_gate.h', 'coproc_protocol_gate_acquire'),
        ('components/factory_c6_hosted/factory_c6_hosted.c', 'esp_hosted_connect_to_slave'),
    ],
    'wifi': [
        ('components/svc_net', None),
        ('components/factory_c6_hosted/factory_c6_hosted.c', 'factory_c6_hosted_start'),
    ],
    'ble': [
        ('components/app_ble', None),
        ('components/svc_scan', None),
    ],
}
for path, symbol in required[args.stage]:
    p = root / path
    if not p.exists():
        raise SystemExit(f'MISSING {path}')
    if symbol and symbol not in p.read_text():
        raise SystemExit(f'MISSING {symbol} in {path}')
print(f'{args.stage}: source prerequisites present; runtime integration NOT verified')
