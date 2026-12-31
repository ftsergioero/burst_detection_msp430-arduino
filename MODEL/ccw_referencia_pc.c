#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#define MAX_SIGNAL_LENGTH 4096
#define MAX_FILENAME 256
#define MAX_LEVELS 5

typedef struct {
    double *data;
    int length;
} Signal;

typedef struct {
    double *approx;
    double **details;
    int levels;
    int *detail_lengths;
} WaveletDecomposition;

// Prototipos de funciones
Signal cargar_senal(const char* filename);
void guardar_ccw(const char* filename, Signal ccw);
void liberar_senal(Signal *senal);
void liberar_descomposicion(WaveletDecomposition *decomp);
double* convolution(const double* signal, int signal_len, const double* filter, int filter_len, int* result_len);
double* downsample(const double* signal, int signal_len, int* new_len);
double* interpolar_senal(const double* senal_original, int len_original, int nueva_longitud);
void normalizar_filtros(double* h, double* g, int len);
int verificar_longitudes(int signal_len, int filter_len);

int main() {
    printf("=== INICIANDO PROCESAMIENTO WAVELET ===\n");
    
    Signal senal_original = cargar_senal("result1.txt");
    if (senal_original.data == NULL) {
        printf("Error: No se pudo cargar la señal\n");
        return 1;
    }
    
    printf("Señal cargada: %d puntos\n", senal_original.length);
    
    // Parámetros
    int niveles = 5;
    
    // Coeficientes de Coiflet 1 corregidos y normalizados
    double h[6] = {-0.0156557281, -0.0727326195, 0.3848648469, 
                   0.8525720202, 0.3378976625, -0.0727326195};
    double g[6] = {0.0727326195, 0.3378976625, -0.8525720202, 
                   0.3848648469, 0.0727326195, -0.0156557281};
    
    // Normalizar filtros
    normalizar_filtros(h, g, 6);
    
    printf("Iniciando descomposición wavelet...\n");
    
    // Descomposición wavelet
    WaveletDecomposition decomp;
    decomp.levels = niveles;
    decomp.details = (double**)malloc(niveles * sizeof(double*));
    decomp.detail_lengths = (int*)malloc(niveles * sizeof(int));
    decomp.approx = NULL;
    
    if (decomp.details == NULL || decomp.detail_lengths == NULL) {
        printf("Error: No se pudo asignar memoria\n");
        liberar_senal(&senal_original);
        return 1;
    }
    
    // Inicializar punteros
    for (int i = 0; i < niveles; i++) {
        decomp.details[i] = NULL;
        decomp.detail_lengths[i] = 0;
    }
    
    double* current_signal = (double*)malloc(senal_original.length * sizeof(double));
    if (current_signal == NULL) {
        printf("Error: No se pudo asignar memoria para current_signal\n");
        liberar_senal(&senal_original);
        free(decomp.details);
        free(decomp.detail_lengths);
        return 1;
    }
    
    memcpy(current_signal, senal_original.data, senal_original.length * sizeof(double));
    int current_len = senal_original.length;
    
    printf("Longitud inicial: %d\n", current_len);
    
    // Variables temporales para manejo de memoria
    double* approx_conv = NULL;
    double* detail_conv = NULL;
    double* approx_down = NULL;
    double* detail_down = NULL;
    
    int success = 1;
    
    for (int level = 0; level < niveles && success; level++) {
        printf("Procesando nivel %d...\n", level + 1);
        
        // Verificar longitud antes de procesar
        if (!verificar_longitudes(current_len, 6)) {
            printf("Error: Longitud insuficiente para procesamiento en nivel %d\n", level + 1);
            success = 0;
            break;
        }
        
        int conv_len_approx, conv_len_detail;
        approx_conv = convolution(current_signal, current_len, h, 6, &conv_len_approx);
        detail_conv = convolution(current_signal, current_len, g, 6, &conv_len_detail);
        
        if (approx_conv == NULL || detail_conv == NULL) {
            printf("Error en convolución nivel %d\n", level + 1);
            success = 0;
            break;
        }
        
        int down_len_approx, down_len_detail;
        approx_down = downsample(approx_conv, conv_len_approx, &down_len_approx);
        detail_down = downsample(detail_conv, conv_len_detail, &down_len_detail);
        
        if (approx_down == NULL || detail_down == NULL) {
            printf("Error en downsampling nivel %d\n", level + 1);
            success = 0;
            break;
        }
        
        // Guardar coeficientes de detalle
        decomp.details[level] = detail_down;
        decomp.detail_lengths[level] = down_len_detail;
        
        printf("  Nivel %d: %d -> %d coeficientes\n", level + 1, current_len, down_len_approx);
        
        // Liberar memoria del nivel anterior
        free(current_signal);
        free(approx_conv);
        free(detail_conv);
        
        // Actualizar para siguiente nivel
        current_signal = approx_down;
        current_len = down_len_approx;
        approx_conv = NULL;
        detail_conv = NULL;
        approx_down = NULL;
        detail_down = NULL;
        
        if (current_len < 6) {  // Mínimo para siguiente convolución
            printf("Advertencia: Muy pocos puntos para continuar después del nivel %d\n", level + 1);
            decomp.levels = level + 1;
            break;
        }
    }
    
    if (success) {
        decomp.approx = current_signal;
    } else {
        // Limpiar en caso de error
        free(current_signal);
        if (approx_conv) free(approx_conv);
        if (detail_conv) free(detail_conv);
        if (approx_down) free(approx_down);
        if (detail_down) free(detail_down);
    }
    
    // Calcular criterio de correlación entre niveles 4 y 5 CON INTERPOLACIÓN
    Signal ccw = {NULL, 0};
    
    if (success && decomp.levels >= 5) {
        double* nivel4 = decomp.details[3];  // Detalle nivel 4
        double* nivel5 = decomp.details[4];  // Detalle nivel 5
        int len4 = decomp.detail_lengths[3];
        int len5 = decomp.detail_lengths[4];
        
        printf("Aplicando criterio de correlación:\n");
        printf("  Nivel 4: %d puntos\n", len4);
        printf("  Nivel 5: %d puntos\n", len5);
        
        if (len4 > 0 && len5 > 0) {
            // INTERPOLAR nivel 5 al tamaño del nivel 4
            double* nivel5_interp = interpolar_senal(nivel5, len5, len4);
            
            if (nivel5_interp != NULL) {
                ccw.data = (double*)malloc(len4 * sizeof(double));
                ccw.length = len4;
                
                if (ccw.data != NULL) {
                    double max_ccw = 0.0;
                    int max_idx = 0;
                    
                    for (int i = 0; i < len4; i++) {
                        // Multiplicación punto a punto y tomar módulo
                        ccw.data[i] = fabs(nivel4[i] * nivel5_interp[i]);
                        
                        if (ccw.data[i] > max_ccw) {
                            max_ccw = ccw.data[i];
                            max_idx = i;
                        }
                    }
                    
                    printf("Resultados CCW:\n");
                    printf("  Máximo del módulo CCW: %.6f (índice %d)\n", max_ccw, max_idx);
                    printf("  Longitud del CCW: %d puntos\n", ccw.length);
                    
                    // Mostrar primeros 10 valores del CCW
                    printf("  Primeros 10 valores del módulo CCW:\n");
                    int mostrar = (len4 < 10) ? len4 : 10;
                    for (int i = 0; i < mostrar; i++) {
                        printf("    [%2d] = %.6f\n", i, ccw.data[i]);
                    }
                    
                    // Guardar el módulo del CCW en archivo
                    guardar_ccw("ccw_modulo.txt", ccw);
                    
                    free(nivel5_interp);
                } else {
                    printf("Error: No se pudo asignar memoria para CCW\n");
                }
            } else {
                printf("Error: No se pudo interpolar el nivel 5\n");
            }
        } else {
            printf("Error: Longitudes inválidas para correlación\n");
        }
    } else {
        if (!success) {
            printf("Error: Falló la descomposición wavelet\n");
        } else {
            printf("Error: No hay suficientes niveles de descomposición (%d/5)\n", decomp.levels);
        }
    }
    
    // Liberar memoria
    liberar_senal(&senal_original);
    liberar_descomposicion(&decomp);
    if (ccw.data != NULL) {
        free(ccw.data);
    }
    
    printf("=== PROCESAMIENTO COMPLETADO ===\n");
    return success ? 0 : 1;
}

void normalizar_filtros(double* h, double* g, int len) {
    double sum_h = 0.0, sum_g = 0.0;
    
    // Calcular normas
    for(int i = 0; i < len; i++) {
        sum_h += h[i] * h[i];
        sum_g += g[i] * g[i];
    }
    
    double norm_h = sqrt(sum_h);
    double norm_g = sqrt(sum_g);
    
    // Normalizar
    for(int i = 0; i < len; i++) {
        h[i] /= norm_h;
        g[i] /= norm_g;
    }
    
    printf("Filtros normalizados (norma L2 = 1)\n");
}

int verificar_longitudes(int signal_len, int filter_len) {
    if (signal_len <= 0) {
        printf("Error: Longitud de señal inválida: %d\n", signal_len);
        return 0;
    }
    if (filter_len <= 0) {
        printf("Error: Longitud de filtro inválida: %d\n", filter_len);
        return 0;
    }
    if (signal_len < filter_len) {
        printf("Error: Señal más corta que el filtro (%d < %d)\n", signal_len, filter_len);
        return 0;
    }
    return 1;
}

double* interpolar_senal(const double* senal_original, int len_original, int nueva_longitud) {
    if (len_original <= 0 || nueva_longitud <= 0) {
        printf("Error: Longitudes inválidas para interpolación (%d -> %d)\n", len_original, nueva_longitud);
        return NULL;
    }
    
    if (nueva_longitud == 1) {
        // Caso especial: solo un punto
        double* senal_interp = (double*)malloc(sizeof(double));
        if (senal_interp != NULL) {
            senal_interp[0] = senal_original[0];
        }
        return senal_interp;
    }
    
    double* senal_interp = (double*)malloc(nueva_longitud * sizeof(double));
    if (senal_interp == NULL) {
        printf("Error: No se pudo asignar memoria para interpolación\n");
        return NULL;
    }
    
    for (int i = 0; i < nueva_longitud; i++) {
        // Calcular posición en el vector original
        double pos = (double)i * (len_original - 1) / (nueva_longitud - 1);
        int idx1 = (int)floor(pos);
        int idx2 = (int)ceil(pos);
        
        if (idx1 < 0) idx1 = 0;
        if (idx2 >= len_original) idx2 = len_original - 1;
        
        if (idx1 == idx2) {
            senal_interp[i] = senal_original[idx1];
        } else {
            double alpha = pos - idx1;
            senal_interp[i] = (1.0 - alpha) * senal_original[idx1] + alpha * senal_original[idx2];
        }
    }
    
    return senal_interp;
}

Signal cargar_senal(const char* filename) {
    Signal senal = {NULL, 0};
    FILE *file = fopen(filename, "r");
    
    if (file == NULL) {
        printf("Error: No se pudo abrir el archivo '%s'\n", filename);
        return senal;
    }
    
    // Contar líneas
    int count = 0;
    char buffer[1024];
    while (fgets(buffer, sizeof(buffer), file) != NULL) {
        double value;
        if (sscanf(buffer, "%lf", &value) == 1) {
            count++;
        }
    }
    
    if (count == 0) {
        printf("Error: Archivo vacío o sin datos numéricos\n");
        fclose(file);
        return senal;
    }
    
    // Reservar memoria
    senal.data = (double*)malloc(count * sizeof(double));
    if (senal.data == NULL) {
        printf("Error: No se pudo asignar memoria para %d puntos\n", count);
        fclose(file);
        senal.length = 0;
        return senal;
    }
    
    // Leer datos
    rewind(file);
    int index = 0;
    while (fgets(buffer, sizeof(buffer), file) != NULL && index < count) {
        double value;
        if (sscanf(buffer, "%lf", &value) == 1) {
            senal.data[index++] = value;
        }
    }
    
    senal.length = count;
    fclose(file);
    
    // Mostrar estadísticas de la señal cargada
    double max_val = senal.data[0], min_val = senal.data[0], sum = 0.0;
    for (int i = 0; i < count; i++) {
        if (senal.data[i] > max_val) max_val = senal.data[i];
        if (senal.data[i] < min_val) min_val = senal.data[i];
        sum += senal.data[i];
    }
    
    printf("Estadísticas señal cargada:\n");
    printf("  Puntos: %d, Mínimo: %.6f, Máximo: %.6f, Media: %.6f\n", 
           count, min_val, max_val, sum/count);
    
    return senal;
}

void guardar_ccw(const char* filename, Signal ccw) {
    FILE *file = fopen(filename, "w");
    if (file == NULL) {
        printf("Error: No se pudo crear el archivo %s\n", filename);
        return;
    }
    
    fprintf(file, "# Módulo del Criterio de Correlación Wavelet (Niveles 4-5)\n");
    fprintf(file, "# Longitud: %d puntos\n", ccw.length);
    fprintf(file, "# Formato: |C_4 × C_5|\n\n");
    
    for (int i = 0; i < ccw.length; i++) {
        fprintf(file, "%.6f\n", ccw.data[i]);
    }
    
    fclose(file);
    printf("Módulo del CCW guardado en: %s\n", filename);
}

void liberar_senal(Signal *senal) {
    if (senal->data != NULL) {
        free(senal->data);
        senal->data = NULL;
    }
    senal->length = 0;
}

void liberar_descomposicion(WaveletDecomposition *decomp) {
    if (decomp->details != NULL) {
        for (int i = 0; i < decomp->levels; i++) {
            if (decomp->details[i] != NULL) {
                free(decomp->details[i]);
                decomp->details[i] = NULL;
            }
        }
        free(decomp->details);
        decomp->details = NULL;
    }
    
    if (decomp->detail_lengths != NULL) {
        free(decomp->detail_lengths);
        decomp->detail_lengths = NULL;
    }
    
    if (decomp->approx != NULL) {
        free(decomp->approx);
        decomp->approx = NULL;
    }
    
    decomp->levels = 0;
}

double* convolution(const double* signal, int signal_len, const double* filter, int filter_len, int* result_len) {
    if (!verificar_longitudes(signal_len, filter_len)) {
        *result_len = 0;
        return NULL;
    }
    
    *result_len = signal_len + filter_len - 1;
    
    if (*result_len <= 0) {
        printf("Error: Longitud de convolución inválida: %d\n", *result_len);
        return NULL;
    }
    
    double* result = (double*)calloc(*result_len, sizeof(double));
    if (result == NULL) {
        printf("Error: No se pudo asignar memoria para convolución\n");
        return NULL;
    }
    
    for (int n = 0; n < *result_len; n++) {
        for (int k = 0; k < filter_len; k++) {
            int idx = n - k;
            if (idx >= 0 && idx < signal_len) {
                result[n] += signal[idx] * filter[k];
            }
        }
    }
    
    return result;
}

double* downsample(const double* signal, int signal_len, int* new_len) {
    if (signal_len <= 0) {
        *new_len = 0;
        return NULL;
    }
    
    *new_len = (signal_len + 1) / 2;  // Incluye punto central si longitud impar
    
    if (*new_len <= 0) {
        printf("Error: Longitud de downsampling inválida: %d\n", *new_len);
        return NULL;
    }
    
    double* result = (double*)malloc(*new_len * sizeof(double));
    if (result == NULL) {
        printf("Error: No se pudo asignar memoria para downsampling\n");
        return NULL;
    }
    
    for (int i = 0; i < *new_len; i++) {
        int source_idx = i * 2;
        if (source_idx < signal_len) {
            result[i] = signal[source_idx];
        } else {
            result[i] = 0.0;  // Zero-padding para longitudes impares
        }
    }
    
    return result;
}