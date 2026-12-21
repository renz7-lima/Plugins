#!/usr/bin/env python3
"""
Kronoson Solis - Calibrador offline de pentodos Koren/Cohen (EF804S y E83F).

Requisitos:
    pip install numpy scipy

Uso:
    python3 Tools/Calibration/fit_koren_tubes.py
    python3 Tools/Calibration/fit_koren_tubes.py --ef804s-csv ef804s.csv --e83f-csv e83f.csv

Formato CSV opcional (con cabecera):
    va,vg1,vg2,ia_mA[,weight]
"""

import argparse
import csv
import numpy as np
from scipy.optimize import least_squares


def softplus(x):
    return np.maximum(x, 0.0) + np.log1p(np.exp(-np.abs(x)))


def koren_e1(vg1, vg2, mu, kp):
    vg2_s = np.maximum(vg2, 1.0e-3)
    return (vg2_s / kp) * softplus(kp * (1.0 / mu + vg1 / vg2_s))


def koren_ip(va, vg1, vg2, mu, ex, kg1, kp, kvb, kp2=0.0):
    e1 = koren_e1(vg1, vg2, mu, kp)
    # Factor 2.0 equivale a (1 + sgn(E1)) ya que E1 > 0 siempre con softplus
    ip = (np.power(np.maximum(e1, 1.0e-12), ex) / kg1) * 2.0 * np.arctan(np.maximum(va, 0.0) / kvb)
    if kp2 > 0.0:
        ip = ip * (1.0 + np.maximum(va, 0.0) / kp2)
    return ip


def eval_with_grad(va, vg1, vg2, mu, ex, kg1, kg2, kp, kvb, kp2):
    vg2_eff = max(vg2, 1.0e-3)
    u = kp * (1.0 / mu + vg1 / vg2_eff)
    if u >= 0.0:
        eu = np.exp(-u)
        sp = u + np.log1p(eu)
        sig = 1.0 / (1.0 + eu)
    else:
        eu = np.exp(u)
        sp = np.log1p(eu)
        sig = eu / (1.0 + eu)

    e1 = max((vg2_eff / kp) * sp, 1.0e-12)
    e1_pow = np.power(e1, ex)
    de1_pow = ex * e1_pow / e1
    de1_dvg1 = sig
    de1_dvg2 = (sp / kp) - (vg1 / vg2_eff) * sig if vg2 > 1.0e-3 else 0.0

    va_eff = max(va, 0.0)
    va_norm = va_eff / kvb
    atan_t = 2.0 * np.arctan(va_norm)
    early_t = (1.0 + va_eff / kp2) if kp2 > 0.0 else 1.0

    ip = (e1_pow / kg1) * atan_t * early_t
    is_ = e1_pow / kg2

    dip_de1 = (de1_pow / kg1) * atan_t * early_t
    dip_dvg1 = dip_de1 * de1_dvg1
    dip_dvg2 = dip_de1 * de1_dvg2
    if va > 0.0:
        datan_dva = 2.0 / (kvb * (1.0 + va_norm * va_norm))
        dearly_dva = (1.0 / kp2) if kp2 > 0.0 else 0.0
        dip_dva = (e1_pow / kg1) * (datan_dva * early_t + atan_t * dearly_dva)
    else:
        dip_dva = 0.0

    dis_de1 = de1_pow / kg2
    dis_dvg1 = dis_de1 * de1_dvg1
    dis_dvg2 = dis_de1 * de1_dvg2
    return ip, is_, dip_dva, dip_dvg1, dip_dvg2, dis_dvg1, dis_dvg2


def load_csv(path):
    rows = []
    with open(path, "r", newline="", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        for row in reader:
            rows.append([
                float(row["va"]),
                float(row["vg1"]),
                float(row["vg2"]),
                float(row["ia_mA"]),
                float(row.get("weight", 1.0) or 1.0),
            ])
    return np.array(rows, dtype=np.float64)


# Puntos digitalizados desde EF804S.pdf (Telefunken EF804)
DEFAULT_EF804S_DATA = np.array([
    # (va, vg1, vg2, ia_mA, weight)
    [250.0,  0.0, 140.0, 7.65,  1.0],
    [250.0, -0.5, 140.0, 6.42,  1.0],
    [250.0, -1.0, 140.0, 5.20,  1.0],
    [250.0, -1.5, 140.0, 4.05,  1.0],
    [250.0, -2.0, 140.0, 3.00, 10.0],  # Punto nominal
    [250.0, -2.5, 140.0, 2.08,  1.0],
    [250.0, -3.0, 140.0, 1.32,  1.0],
    [250.0, -3.5, 140.0, 0.74,  1.0],
    [250.0, -4.0, 140.0, 0.34,  1.0],
    [250.0, -4.5, 140.0, 0.12,  1.0],
    [250.0, -5.0, 140.0, 0.03,  1.0],
    [250.0, -1.0, 180.0, 7.80,  1.0],
    [250.0, -2.0, 180.0, 5.20,  1.0],
    [250.0, -3.0, 180.0, 3.00,  1.0],
    [250.0, -4.0, 180.0, 1.35,  1.0],
    [250.0,  0.0, 100.0, 4.90,  1.0],
    [250.0, -1.0, 100.0, 2.90,  1.0],
    [250.0, -2.0, 100.0, 1.30,  1.0],
    [250.0, -3.0, 100.0, 0.30,  1.0],
    [250.0,  0.0,  60.0, 2.40,  1.0],
    [250.0, -1.0,  60.0, 1.00,  1.0],
    [250.0, -2.0,  60.0, 0.15,  1.0],
    [ 25.0,  0.0, 140.0, 6.45,  1.0],
    [ 50.0,  0.0, 140.0, 7.25,  1.0],
    [100.0,  0.0, 140.0, 7.52,  1.0],
    [200.0,  0.0, 140.0, 7.62,  1.0],
    [400.0,  0.0, 140.0, 7.75,  1.0],
    [ 50.0, -1.0, 140.0, 4.95,  1.0],
    [100.0, -1.0, 140.0, 5.12,  1.0],
    [350.0, -1.0, 140.0, 5.28,  1.0],
    [ 50.0, -2.0, 140.0, 2.85,  1.0],
    [100.0, -2.0, 140.0, 2.93,  1.0],
    [500.0, -2.0, 140.0, 3.12,  1.0],
], dtype=np.float64)

# Puntos digitalizados desde E83F.pdf (Philips E83F)
DEFAULT_E83F_DATA = np.array([
    # (va, vg1, vg2, ia_mA, weight)
    [210.0,      0.0,    120.0,    34.00,  1.5],
    [210.0,     -0.5,    120.0,    27.50,  1.5],
    [210.0,     -1.0,    120.0,    21.30,  1.5],
    [210.0,     -1.5,    120.0,    15.30,  1.5],
    [208.0035,  -1.9965, 118.0035, 10.00, 12.0],  # Nominal Col I (Rk=165 Ohm)
    [210.0,     -2.5,    120.0,     5.70,  1.5],
    [210.0,     -3.0,    120.0,     2.80,  1.5],
    [210.0,     -3.5,    120.0,     1.30,  1.2],
    [210.0,     -4.0,    120.0,     0.55,  1.0],
    [208.2,     -1.8,    108.68,    8.30,  4.0],  # Clase A
    [210.0,      0.0,    150.0,    46.00,  1.0],
    [210.0,     -1.0,    150.0,    31.00,  1.0],
    [210.0,     -2.0,    150.0,    18.00,  1.0],
    [210.0,     -3.0,    150.0,     8.50,  1.0],
    [210.0,     -4.0,    150.0,     3.00,  1.0],
    [210.0,     -5.0,    150.0,     0.80,  0.8],
    [ 20.0,      0.0,    120.0,    24.00,  1.2],
    [ 40.0,      0.0,    120.0,    30.50,  1.2],
    [ 80.0,      0.0,    120.0,    32.50,  1.0],
    [150.0,      0.0,    120.0,    33.50,  1.0],
    [250.0,      0.0,    120.0,    34.50,  1.0],
    [ 50.0,     -2.0,    120.0,     9.20,  1.0],
    [100.0,     -2.0,    120.0,     9.60,  1.0],
    [300.0,     -2.0,    120.0,    10.35,  1.2],
], dtype=np.float64)


def fit_tube(name, data, nom_va, nom_vg1, nom_vg2, target_ig2_mA, target_s_mAV, target_ri_MOhm,
             init_guess, bounds, s_weight, ri_weight, mu_weight):
    def residuals(params):
        mu, ex, kg1, kp, kvb, kp2 = params
        pred_mA = koren_ip(data[:, 0], data[:, 1], data[:, 2], mu, ex, kg1, kp, kvb, kp2) * 1.0e3
        eps = 1.0e-4
        s_nom = (
            koren_ip(nom_va, nom_vg1 + eps, nom_vg2, mu, ex, kg1, kp, kvb, kp2)
            - koren_ip(nom_va, nom_vg1 - eps, nom_vg2, mu, ex, kg1, kp, kvb, kp2)
        ) / (2.0 * eps)
        ga_nom = (
            koren_ip(nom_va + 0.1, nom_vg1, nom_vg2, mu, ex, kg1, kp, kvb, kp2)
            - koren_ip(nom_va - 0.1, nom_vg1, nom_vg2, mu, ex, kg1, kp, kvb, kp2)
        ) / 0.2
        ri_MOhm = 1.0 / max(ga_nom, 1.0e-12) / 1.0e6
        res_list = [
            (pred_mA - data[:, 3]) * data[:, 4],
            [(s_nom * 1.0e3 - target_s_mAV) * s_weight],
            [(ri_MOhm - target_ri_MOhm) * ri_weight],
        ]
        if mu_weight > 0.0:
            res_list.append([(mu - 38.0) * mu_weight])
        return np.concatenate(res_list)

    sol = least_squares(residuals, init_guess, bounds=bounds)
    mu, ex, kg1, kp, kvb, kp2 = sol.x

    e1_nom = koren_e1(nom_vg1, nom_vg2, mu, kp)
    kg2 = np.power(max(e1_nom, 1.0e-12), ex) / (target_ig2_mA * 1.0e-3)

    ip_n, is_n, dpa, dpg1, _, _, _ = eval_with_grad(nom_va, nom_vg1, nom_vg2, mu, ex, kg1, kg2, kp, kvb, kp2)
    pred = koren_ip(data[:, 0], data[:, 1], data[:, 2], mu, ex, kg1, kp, kvb, kp2) * 1.0e3
    rmse = float(np.sqrt(np.mean((pred - data[:, 3]) ** 2)))

    # Verificar Jacobiano analítico frente a diferencias finitas centrales
    h = 1.0e-6
    _, _, j_pa, j_pg1, j_pg2, j_sg1, j_sg2 = eval_with_grad(nom_va, nom_vg1, nom_vg2, mu, ex, kg1, kg2, kp, kvb, kp2)
    fd_pa = (eval_with_grad(nom_va + h, nom_vg1, nom_vg2, mu, ex, kg1, kg2, kp, kvb, kp2)[0]
             - eval_with_grad(nom_va - h, nom_vg1, nom_vg2, mu, ex, kg1, kg2, kp, kvb, kp2)[0]) / (2.0 * h)
    fd_pg1 = (eval_with_grad(nom_va, nom_vg1 + h, nom_vg2, mu, ex, kg1, kg2, kp, kvb, kp2)[0]
              - eval_with_grad(nom_va, nom_vg1 - h, nom_vg2, mu, ex, kg1, kg2, kp, kvb, kp2)[0]) / (2.0 * h)
    fd_pg2 = (eval_with_grad(nom_va, nom_vg1, nom_vg2 + h, mu, ex, kg1, kg2, kp, kvb, kp2)[0]
              - eval_with_grad(nom_va, nom_vg1, nom_vg2 - h, mu, ex, kg1, kg2, kp, kvb, kp2)[0]) / (2.0 * h)
    fd_sg1 = (eval_with_grad(nom_va, nom_vg1 + h, nom_vg2, mu, ex, kg1, kg2, kp, kvb, kp2)[1]
              - eval_with_grad(nom_va, nom_vg1 - h, nom_vg2, mu, ex, kg1, kg2, kp, kvb, kp2)[1]) / (2.0 * h)
    fd_sg2 = (eval_with_grad(nom_va, nom_vg1, nom_vg2 + h, mu, ex, kg1, kg2, kp, kvb, kp2)[1]
              - eval_with_grad(nom_va, nom_vg1, nom_vg2 - h, mu, ex, kg1, kg2, kp, kvb, kp2)[1]) / (2.0 * h)
    max_j_err = max(abs(j_pa - fd_pa), abs(j_pg1 - fd_pg1), abs(j_pg2 - fd_pg2),
                    abs(j_sg1 - fd_sg1), abs(j_sg2 - fd_sg2))

    print(f"\n=== {name} ===")
    print(f"mu={mu:.6f}, ex={ex:.6f}, kg1={kg1:.4f}, kg2={kg2:.4f}, kp={kp:.4f}, kvb={kvb:.4f}, kp2={kp2:.2f}")
    print(f"Nom: Ia={ip_n*1e3:.4f} mA, Ig2={is_n*1e3:.4f} mA, S={dpg1*1e3:.4f} mA/V, Ri={1.0/dpa/1e6:.4f} MOhm")
    print(f"RMSE={rmse:.4f} mA ({len(data)} pts), max|J_ana - J_fd|={max_j_err:.3e}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--ef804s-csv", type=str, default=None)
    parser.add_argument("--e83f-csv", type=str, default=None)
    args = parser.parse_args()

    ef_data = load_csv(args.ef804s_csv) if args.ef804s_csv else DEFAULT_EF804S_DATA
    e83_data = load_csv(args.e83f_csv) if args.e83f_csv else DEFAULT_E83F_DATA

    fit_tube(
        "EF804S", ef_data,
        nom_va=250.0, nom_vg1=-2.0, nom_vg2=140.0,
        target_ig2_mA=0.6, target_s_mAV=2.0, target_ri_MOhm=2.0,
        init_guess=[38.0, 1.35, 2200.0, 200.0, 6.0, 8500.0],
        bounds=([25.0, 1.0, 100.0, 10.0, 0.5, 500.0], [55.0, 2.5, 50000.0, 2000.0, 200.0, 1.0e6]),
        s_weight=8.0, ri_weight=3.0, mu_weight=0.0,
    )

    fit_tube(
        "E83F", e83_data,
        nom_va=208.0035, nom_vg1=-1.9965, nom_vg2=118.0035,
        target_ig2_mA=2.1, target_s_mAV=9.0, target_ri_MOhm=0.5,
        init_guess=[38.0, 1.33, 425.0, 194.0, 10.0, 24000.0],
        bounds=([25.0, 1.0, 10.0, 10.0, 0.5, 500.0], [55.0, 2.5, 10000.0, 2000.0, 200.0, 1.0e6]),
        s_weight=6.0, ri_weight=10.0, mu_weight=1.0,
    )


if __name__ == "__main__":
    main()
