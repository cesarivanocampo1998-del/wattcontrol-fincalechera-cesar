#include <iostream>
#include <iomanip>
#include <string>
#include <cctype>

using namespace std;

// ==========================================
// DIRECTIVAS Y CONSTANTES DEL NEGOCIO (Finca Lechera)
// ==========================================
#define DIAS_SEMANA 7
#define HORAS_DIA 24
#define NUM_CARGAS 3
#define PRECIO_CARO 850.0
#define NIVEL_EMBALSE_ALERTA 40.0
#define POTENCIA_CONTRATADA 7.0

// ==========================================
// 1. CLASE BASE ABSTRACTA: Carga
// ==========================================
class Carga {
protected:
    string nombre;
    double potenciaKW;
    bool encendida;
    int horasUso;
    double kwhAcumulados;

public:
    Carga(string nom, double pot)
        : nombre(nom), potenciaKW(pot), encendida(false), horasUso(0), kwhAcumulados(0.0) {}

    virtual ~Carga() {}

    virtual bool debeEncender(double precioActual, double nivelEmbalses, bool esHoraPico) = 0;

    string getNombre() const { return nombre; }
    double getPotencia() const { return potenciaKW; }
    bool estaEncendida() const { return encendida; }
    int getHorasUso() const { return horasUso; }
    double getKwhAcumulados() const { return kwhAcumulados; }

    void setEncendida(bool estado) { encendida = estado; }

    void registrarHoraActiva() {
        encendida = true;
        horasUso++;
        kwhAcumulados += potenciaKW;
    }

    void cancelarUltimaHoraActiva() {
        if (encendida && horasUso > 0) {
            horasUso--;
            kwhAcumulados -= potenciaKW;
        }
        encendida = false;
    }

    void reiniciarEstadisticas() {
        encendida = false;
        horasUso = 0;
        kwhAcumulados = 0.0;
    }
};

// ==========================================
// 2. CLASE HIJA: CargaCritica
// ==========================================
class CargaCritica : public Carga {
public:
    CargaCritica(string nom, double pot) : Carga(nom, pot) {}

    bool debeEncender(double precioActual, double nivelEmbalses, bool esHoraPico) override {
        (void)precioActual;
        (void)nivelEmbalses;
        (void)esHoraPico;
        registrarHoraActiva();
        return true;
    }
};

// ==========================================
// 3. CLASE HIJA: CargaAplazable
// ==========================================
class CargaAplazable : public Carga {
private:
    int horasMinimasRequeridas;

public:
    CargaAplazable(string nom, double pot, int hMin)
        : Carga(nom, pot), horasMinimasRequeridas(hMin) {}

    bool debeEncender(double precioActual, double nivelEmbalses, bool esHoraPico) override {
        if (nivelEmbalses < NIVEL_EMBALSE_ALERTA || esHoraPico || precioActual > PRECIO_CARO) {
            encendida = false;
            return false;
        }
        registrarHoraActiva();
        return true;
    }

    void apagarForzoso() {
        cancelarUltimaHoraActiva();
    }

    int getHorasMinimas() const { return horasMinimasRequeridas; }
};

// ==========================================
// 4. CLASE MEDIDOR
// ==========================================
class Medidor {
private:
    double costoAcumuladoGestor;
    double costoSinGestor;

public:
    Medidor() : costoAcumuladoGestor(0.0), costoSinGestor(0.0) {}

    void registrarCostoHora(double costoGestorHora, double costoSinGestorHora) {
        costoAcumuladoGestor += costoGestorHora;
        costoSinGestor += costoSinGestorHora;
    }

    void reiniciar() {
        costoAcumuladoGestor = 0.0;
        costoSinGestor = 0.0;
    }

    double getCostoGestor() const { return costoAcumuladoGestor; }
    double getCostoSinGestor() const { return costoSinGestor; }
};

// ==========================================
// 5. CLASE MERCADO (Matriz PRECIOS[7][24])
// ==========================================
class Mercado {
private:
    double PRECIOS[DIAS_SEMANA][HORAS_DIA];

public:
    Mercado() {
        // Precios semanales (COP/kWh) inspirados en franjas diarias y picos de 18:00 a 21:00
        double baseSemana[DIAS_SEMANA][HORAS_DIA] = {
            // Lunes
            {490,470,450,440,460,520,610,690,740,720,680,660,650,640,630,660,730,820,960,1040,990,870,690,550},
            // Martes
            {480,465,450,445,465,530,620,700,750,710,675,660,655,645,635,670,740,830,970,1060,1010,880,700,560},
            // Miercoles
            {485,460,445,440,460,525,615,695,745,705,670,650,640,630,625,660,735,825,955,1030,985,860,685,545},
            // Jueves
            {495,475,455,450,470,540,630,710,760,720,680,665,650,640,635,675,750,840,980,1075,1020,890,710,565},
            // Viernes
            {500,480,460,455,475,545,625,705,755,715,675,655,645,635,630,670,745,835,965,1050,995,875,705,570},
            // Sabado
            {460,440,425,420,435,480,550,610,660,650,620,600,590,580,575,610,680,770,910,980,930,820,660,520},
            // Domingo
            {440,420,410,405,420,460,520,580,620,610,585,570,560,550,545,580,650,740,880,950,900,790,630,500}
        };

        for (int d = 0; d < DIAS_SEMANA; d++) {
            for (int h = 0; h < HORAS_DIA; h++) {
                PRECIOS[d][h] = baseSemana[d][h];
            }
        }
    }

    double precio(int dia, int hora) const {
        if (dia < 0 || dia >= DIAS_SEMANA || hora < 0 || hora >= HORAS_DIA) {
            return 0.0;
        }
        return PRECIOS[dia][hora];
    }

    double embalseHora(int dia, int hora) const {
        // Nivel de embalses variando entre 35% y 78% según día y franja
        double base = 68.0 - (dia * 2.5);
        if (hora >= 18 && hora <= 21) {
            base -= 18.0;
        } else if (hora >= 1 && hora <= 5) {
            base += 6.0;
        }
        if (base < 35.0) base = 35.0;
        if (base > 85.0) base = 85.0;
        return base;
    }
};

// ==========================================
// FUNCIONES PROPIAS Y SOBRECARGADAS
// ==========================================
double costo(float kw, float precioUnitario) {
    return static_cast<double>(kw) * static_cast<double>(precioUnitario);
}

double costo(float costos[], int n) {
    double suma = 0.0;
    for (int i = 0; i < n; i++) {
        suma += static_cast<double>(costos[i]);
    }
    return suma;
}

double promedio(const double valores[], int n) {
    if (n <= 0) return 0.0;
    double suma = 0.0;
    for (int i = 0; i < n; i++) {
        suma += valores[i];
    }
    return suma / n;
}

int horaMasCara(const double costosDia[HORAS_DIA]) {
    int idxMax = 0;
    for (int h = 1; h < HORAS_DIA; h++) {
        if (costosDia[h] > costosDia[idxMax]) {
            idxMax = h;
        }
    }
    return idxMax;
}

int diaMasCaro(const double totalesDia[DIAS_SEMANA]) {
    int idxMax = 0;
    for (int d = 1; d < DIAS_SEMANA; d++) {
        if (totalesDia[d] > totalesDia[idxMax]) {
            idxMax = d;
        }
    }
    return idxMax;
}

bool validarTextoRequerido(const string& texto) {
    if (texto.empty()) return false;
    if (texto.length() < 3) return false;
    unsigned char primera = static_cast<unsigned char>(texto.at(0));
    if (!isalpha(primera) || !isupper(primera)) return false;
    return true;
}

// ==========================================
// 6. CLASE NEGOCIO (Agregación de Cargas + Asociación a Mercado)
// ==========================================
class Negocio {
private:
    string nombreNegocio;
    string nombreResponsable;
    Carga* cargas[NUM_CARGAS];
    Mercado* mercado;
    Medidor medidor;
    double costos[DIAS_SEMANA][HORAS_DIA];
    int diasCumplidosAplazables[NUM_CARGAS];
    bool simulacionRealizada;

    string nombreDia(int d) const {
        const char* dias[DIAS_SEMANA] = {
            "Lunes", "Martes", "Miercoles", "Jueves", "Viernes", "Sabado", "Domingo"
        };
        return (d >= 0 && d < DIAS_SEMANA) ? dias[d] : "Dia";
    }

public:
    Negocio(Carga* c0, Carga* c1, Carga* c2, Mercado* m)
        : nombreNegocio("Finca Lechera"), nombreResponsable("Responsable"),
          mercado(m), simulacionRealizada(false) {
        cargas[0] = c0;
        cargas[1] = c1;
        cargas[2] = c2;

        for (int d = 0; d < DIAS_SEMANA; d++) {
            for (int h = 0; h < HORAS_DIA; h++) {
                costos[d][h] = 0.0;
            }
        }
        for (int i = 0; i < NUM_CARGAS; i++) {
            diasCumplidosAplazables[i] = 0;
        }
    }

    void configurarDatos(const string& neg, const string& resp) {
        nombreNegocio = neg;
        nombreResponsable = resp;
    }

    void evaluarHoraPuntual(int dia, int hora) {
        if (mercado == nullptr) return;
        double p = mercado->precio(dia, hora);
        double e = mercado->embalseHora(dia, hora);
        bool pico = (hora >= 18 && hora <= 21);

        cout << "\n--- EVALUACION PUNTUAL (" << nombreDia(dia) << " | Hora " << hora
             << ":00 | Precio: $" << p << " | Embalses: " << e << "%) ---\n";

        double potEncendida = 0.0;
        for (int i = 0; i < NUM_CARGAS; i++) {
            // Evaluamos sin alterar el acumulado semanal
            bool enc = (i == 0) ? true : !(e < NIVEL_EMBALSE_ALERTA || pico || p > PRECIO_CARO);
            cargas[i]->setEncendida(enc);
            if (enc) potEncendida += cargas[i]->getPotencia();
            cout << "- " << cargas[i]->getNombre() << " (" << cargas[i]->getPotencia()
                 << " kW): " << (enc ? "ENCENDIDA" : "APLAZADA/APAGADA") << "\n";
        }
        cout << "Potencia encendida: " << potEncendida << " kW / Contratada: " << POTENCIA_CONTRATADA << " kW\n";
    }

    void simularSemanaReal() {
        if (mercado == nullptr) return;

        medidor.reiniciar();
        for (int i = 0; i < NUM_CARGAS; i++) {
            cargas[i]->reiniciarEstadisticas();
            diasCumplidosAplazables[i] = 0;
        }

        double potenciaTotalInstalada = 0.0;
        for (int i = 0; i < NUM_CARGAS; i++) {
            potenciaTotalInstalada += cargas[i]->getPotencia();
        }

        int alertasSobrecarga = 0;

        for (int d = 0; d < DIAS_SEMANA; d++) {
            int horasDiaAplazable[NUM_CARGAS] = {0, 0, 0};

            for (int h = 0; h < HORAS_DIA; h++) {
                double tarifa = mercado->precio(d, h);
                double embalses = mercado->embalseHora(d, h);
                bool esPico = (h >= 18 && h <= 21);

                double potActiva = 0.0;
                for (int i = 0; i < NUM_CARGAS; i++) {
                    if (cargas[i]->debeEncender(tarifa, embalses, esPico)) {
                        potActiva += cargas[i]->getPotencia();
                    }
                }

                // Regla de potencia contratada: si excede, apagar carga aplazable de mayor potencia
                if (potActiva > POTENCIA_CONTRATADA) {
                    int idxMayor = -1;
                    double mayorPot = -1.0;
                    for (int i = 1; i < NUM_CARGAS; i++) {
                        if (cargas[i]->estaEncendida() && cargas[i]->getPotencia() > mayorPot) {
                            mayorPot = cargas[i]->getPotencia();
                            idxMayor = i;
                        }
                    }
                    if (idxMayor != -1) {
                        CargaAplazable* cap = dynamic_cast<CargaAplazable*>(cargas[idxMayor]);
                        if (cap != nullptr) {
                            cap->apagarForzoso();
                            alertasSobrecarga++;
                        }
                    }
                }

                // Recalcular potencia real encendida y guardar costo de la hora en costos[d][h]
                double potFinalHora = 0.0;
                for (int i = 0; i < NUM_CARGAS; i++) {
                    if (cargas[i]->estaEncendida()) {
                        potFinalHora += cargas[i]->getPotencia();
                        horasDiaAplazable[i]++;
                    }
                }

                double costoHoraGestor = costo(static_cast<float>(potFinalHora), static_cast<float>(tarifa));
                double costoHoraSinGestor = costo(static_cast<float>(potenciaTotalInstalada), static_cast<float>(tarifa));

                costos[d][h] = costoHoraGestor;
                medidor.registrarCostoHora(costoHoraGestor, costoHoraSinGestor);
            }

            // Verificar cumplimiento diario de horas minimas para cargas aplazables
            for (int i = 1; i < NUM_CARGAS; i++) {
                CargaAplazable* cap = dynamic_cast<CargaAplazable*>(cargas[i]);
                if (cap != nullptr && horasDiaAplazable[i] >= cap->getHorasMinimas()) {
                    diasCumplidosAplazables[i]++;
                }
            }
        }

        simulacionRealizada = true;
        cout << "\n[OK] Simulacion de la semana real (7x24) completada. Alertas de sobrecarga: "
             << alertasSobrecarga << "\n";
    }

    void mostrarReporteSemanal() const {
        if (!simulacionRealizada) {
            cout << "\n[AVISO] Primero ejecuta la opcion 'Simular la semana real'.\n";
            return;
        }

        double totalesDia[DIAS_SEMANA] = {0.0};
        int mejorHoraSemanaDia = 0;
        int mejorHoraSemanaHora = 0;
        double mayorCostoHora = -1.0;

        cout << "\n====================================================================\n";
        cout << "               REPORTE SEMANAL - " << nombreNegocio << "\n";
        cout << "               Responsable: " << nombreResponsable << "\n";
        cout << "====================================================================\n";
        cout << left << setw(12) << "Dia"
             << right << setw(16) << "Costo Dia ($)"
             << right << setw(16) << "Prom. Hora ($)"
             << right << setw(14) << "Hora Cara" << "\n";
        cout << "--------------------------------------------------------------------\n";

        for (int d = 0; d < DIAS_SEMANA; d++) {
            float costosFloatDia[HORAS_DIA];
            for (int h = 0; h < HORAS_DIA; h++) {
                costosFloatDia[h] = static_cast<float>(costos[d][h]);
                if (costos[d][h] > mayorCostoHora) {
                    mayorCostoHora = costos[d][h];
                    mejorHoraSemanaDia = d;
                    mejorHoraSemanaHora = h;
                }
            }

            totalesDia[d] = costo(costosFloatDia, HORAS_DIA);
            double promDia = promedio(costos[d], HORAS_DIA);
            int hCara = horaMasCara(costos[d]);

            cout << left << setw(12) << nombreDia(d)
                 << right << setw(16) << fixed << setprecision(0) << totalesDia[d]
                 << right << setw(16) << fixed << setprecision(1) << promDia
                 << right << setw(11) << hCara << ":00\n";
        }

        int idxDiaCaro = diaMasCaro(totalesDia);
        double costoConGestor = medidor.getCostoGestor();
        double costoSinGestor = medidor.getCostoSinGestor();
        double ahorroSemanal = costoSinGestor - costoConGestor;
        double proyeccionMensual = ahorroSemanal * 4.0;

        cout << "--------------------------------------------------------------------\n";
        cout << "Dia mas caro de la semana:  " << nombreDia(idxDiaCaro)
             << " ($" << fixed << setprecision(0) << totalesDia[idxDiaCaro] << ")\n";
        cout << "Hora mas cara de la semana: " << nombreDia(mejorHoraSemanaDia)
             << " a las " << mejorHoraSemanaHora << ":00 ($" << mayorCostoHora << ")\n";
        cout << "Costo con gestor:           $" << costoConGestor << "\n";
        cout << "Costo sin gestor:           $" << costoSinGestor << "\n";
        cout << "Ahorro semanal:             $" << ahorroSemanal << "\n";
        cout << "Proyeccion ahorro mensual:  $" << proyeccionMensual << " (x4)\n";

        cout << "\n--- ENERGIA (kWh) Y CUMPLIMIENTO POR CARGA ---\n";
        for (int i = 0; i < NUM_CARGAS; i++) {
            cout << "- " << cargas[i]->getNombre()
                 << " | Horas: " << cargas[i]->getHorasUso() << " h"
                 << " | Energia: " << fixed << setprecision(1) << cargas[i]->getKwhAcumulados() << " kWh";

            CargaAplazable* cap = dynamic_cast<CargaAplazable*>(cargas[i]);
            if (cap != nullptr) {
                cout << " | Dias con min. " << cap->getHorasMinimas()
                     << "h: " << diasCumplidosAplazables[i] << "/" << DIAS_SEMANA;
            }
            cout << "\n";
        }
        cout << "====================================================================\n";
    }
};

// ==========================================
// MAIN CORTO Y LIMPIO
// ==========================================
int main() {
    string negocioStr, responsableStr;

    cout << "=== WATTCONTROL EA3 - FINCA LECHERA ===\n";
    do {
        cout << "Ingrese nombre del negocio (min. 3 letras, inicial mayuscula): ";
        getline(cin, negocioStr);
    } while (!validarTextoRequerido(negocioStr));

    do {
        cout << "Ingrese nombre del responsable (min. 3 letras, inicial mayuscula): ";
        getline(cin, responsableStr);
    } while (!validarTextoRequerido(responsableStr));

    Mercado mercado;
    CargaCritica tanque("Tanque de Enfriamiento", 3.0);
    CargaAplazable bomba("Bomba de Agua", 2.2, 4);
    CargaAplazable picadora("Picadora / Ordenadora", 4.0, 3);

    Negocio negocio(&tanque, &bomba, &picadora, &mercado);
    negocio.configurarDatos(negocioStr, responsableStr);

    int opcion = -1;
    do {
        cout << "\n--- MENU PRINCIPAL ---\n";
        cout << "1. Evaluar carga en un dia y hora puntual\n";
        cout << "2. Simular la semana real (7x24)\n";
        cout << "3. Ver reporte semanal y conclusiones de energia\n";
        cout << "0. Salir\n";
        cout << "Opcion: ";
        cin >> opcion;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
            opcion = -1;
        }

        switch (opcion) {
            case 1: {
                int d = -1, h = -1;
                do {
                    cout << "Dia (0=Lun .. 6=Dom): ";
                    cin >> d;
                } while (d < 0 || d > 6);
                do {
                    cout << "Hora (0..23): ";
                    cin >> h;
                } while (h < 0 || h > 23);
                negocio.evaluarHoraPuntual(d, h);
                break;
            }
            case 2:
                negocio.simularSemanaReal();
                break;
            case 3:
                negocio.mostrarReporteSemanal();
                break;
            case 0:
                cout << "Saliendo de WattControl...\n";
                break;
            default:
                cout << "Opcion no valida.\n";
        }
    } while (opcion != 0);

    return 0;
}