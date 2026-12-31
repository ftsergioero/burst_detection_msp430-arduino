% Cargar la señal desde el archivo .txt
datos = load('presion_4_valores.txt'); % Reemplaza 'tu_senal.txt' con tu archivo
fs = 200; % Frecuencia de muestreo (200 Hz)
duracion_intervalo = 2; % Duración de cada intervalo en segundos (2s)
muestras_por_intervalo = fs * duracion_intervalo; % Muestras por intervalo (400)

% Verificar si la señal es lo suficientemente larga
if length(datos) < muestras_por_intervalo
    error('La señal es más corta que un intervalo de 2 segundos.');
end

% Calcular número máximo de intervalos completos
num_intervalos_completos = floor(length(datos) / muestras_por_intervalo);

% Si hay más de 4 intervalos completos, usar solo 4
if num_intervalos_completos > 4
    num_intervalos = 4;
    datos = datos(1:4*muestras_por_intervalo); % Truncar a solo 4 intervalos
else
    num_intervalos = num_intervalos_completos;
end

fprintf('Procesando %d intervalos completos de %d muestras cada uno\n', num_intervalos, muestras_por_intervalo);
fprintf('Muestras totales utilizadas: %d\n', num_intervalos * muestras_por_intervalo);

% Crear la carpeta 'split_SERGIO' si no existe
carpeta_salida = 'split';

subcarpetas = {'fuga', 'ruido'};

if ~exist(carpeta_salida, 'dir')
    mkdir(carpeta_salida);
end

for i = 1:length(subcarpetas)
    subcarpeta = fullfile(carpeta_salida, subcarpetas{i});
    if ~exist(subcarpeta, 'dir')
        mkdir(subcarpeta);
    end
end

%% Configuración de gráficas (mejoradas)
color_original = [0, 0.4470, 0.7410]; % Azul MATLAB
color_intervalo = [0.8500, 0.3250, 0.0980]; % Naranja MATLAB
ancho_linea = 1.5; % Grosor de línea
tamano_fuente = 12; % Tamaño de fuente para etiquetas

%% Graficar la señal original (mejorada)
figure('Position', [100, 100, 900, 400]); % Tamaño personalizado
plot((0:length(datos)-1)/fs, datos, 'Color', color_original, 'LineWidth', ancho_linea);
title('Señal Original (Solo intervalos completos)', 'FontSize', tamano_fuente+2, 'FontWeight', 'bold');
xlabel('Tiempo (s)', 'FontSize', tamano_fuente, 'FontWeight', 'bold');
ylabel('Amplitud', 'FontSize', tamano_fuente, 'FontWeight', 'bold');
grid on;
set(gca, 'FontSize', tamano_fuente); % Tamaño de fuente en ejes
xlim([0, length(datos)/fs]); % Ajustar límites del eje X

% Marcar los intervalos completos
hold on;
for i = 1:num_intervalos
    x_pos = (i-1) * duracion_intervalo;
    plot([x_pos, x_pos], ylim, '--r', 'LineWidth', 1);
end
plot([num_intervalos * duracion_intervalo, num_intervalos * duracion_intervalo], ylim, '--r', 'LineWidth', 1);
hold off;

%% Dividir la señal en intervalos de 2 segundos y graficar cada uno
for i = 1:num_intervalos 
    % Extraer el intervalo actual (400 muestras exactas)
    inicio = (i-1) * muestras_por_intervalo + 1;
    fin = i * muestras_por_intervalo;
    intervalo = datos(inicio:fin);
    tiempo_intervalo = (inicio-1:fin-1)/fs; % Vector de tiempo para el intervalo
    
    % Guardar el intervalo en un archivo .txt
    nombre_archivo = fullfile(carpeta_salida, sprintf('intervalo_%d.txt', i));
    dlmwrite(nombre_archivo, intervalo, 'precision', '%.6f');
    
    % Graficar el intervalo (con estilo mejorado)
    figure('Position', [100, 100, 900, 400]); % Tamaño personalizado
    plot(tiempo_intervalo, intervalo, 'Color', color_intervalo, 'LineWidth', ancho_linea);
    title(sprintf('Intervalo %d (%.1f - %.1f s) - %d muestras', i, tiempo_intervalo(1), tiempo_intervalo(end), length(intervalo)), ...
        'FontSize', tamano_fuente+2, 'FontWeight', 'bold');
    xlabel('Tiempo (s)', 'FontSize', tamano_fuente, 'FontWeight', 'bold');
    ylabel('Amplitud', 'FontSize', tamano_fuente, 'FontWeight', 'bold');
    grid on;
    set(gca, 'FontSize', tamano_fuente);
    xlim([tiempo_intervalo(1), tiempo_intervalo(end)]); % Ajustar límites del eje X
    
    % Añadir línea vertical en el inicio y fin para mayor claridad
    hold on;
    plot([tiempo_intervalo(1), tiempo_intervalo(1)], ylim, '--k', 'LineWidth', 1);
    plot([tiempo_intervalo(end), tiempo_intervalo(end)], ylim, '--k', 'LineWidth', 1);
    hold off;
end

% Información final
fprintf('\n¡Proceso completado!\n');
fprintf('Intervalos guardados en: %s\n', carpeta_salida);
fprintf('Cada intervalo contiene exactamente %d muestras\n', muestras_por_intervalo);

% Mostrar información sobre los datos no procesados
muestras_no_procesadas = length(datos) - (num_intervalos * muestras_por_intervalo);
if muestras_no_procesadas > 0
    fprintf('Datos no procesados: %d muestras (%.2f segundos)\n', ...
            muestras_no_procesadas, muestras_no_procesadas/fs);
end
