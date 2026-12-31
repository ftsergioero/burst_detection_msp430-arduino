%% Script para procesar archivos TXT con señales a 400Hz
clear all; close all; clc;

%% Configuración de parámetros
frecuencia_original = 400;    % Hz
frecuencia_submuestreo = 200; % Hz - SUBMUESTREO A 200 Hz
factor_submuestreo = frecuencia_original / frecuencia_submuestreo;

%% Seleccionar archivos TXT
[archivos, ruta] = uigetfile('*.txt', 'Seleccione los archivos TXT', 'MultiSelect', 'on');

% Si solo se selecciona un archivo, convertirlo en cell array
if ischar(archivos)
    archivos = {archivos};
end

%% Crear directorio para señales submuestreadas
nombre_directorio = 'senales submuestreadas a 200 Hz';
ruta_submuestreadas = fullfile(ruta, nombre_directorio);

% Verificar si el directorio existe, si no, crearlo
if ~exist(ruta_submuestreadas, 'dir')
    mkdir(ruta_submuestreadas);
    fprintf('? Directorio creado: %s\n', ruta_submuestreadas);
else
    fprintf('? Directorio ya existe: %s\n', ruta_submuestreadas);
end

%% Procesar cada archivo
for i = 1:length(archivos)
    nombre_archivo = archivos{i};
    nombre_completo = fullfile(ruta, nombre_archivo);
    
    fprintf('Procesando archivo: %s\n', nombre_archivo);
    
    try
        %% Cargar datos del archivo TXT
        datos = load(nombre_completo);
        
        % Verificar que el archivo contenga datos
        if isempty(datos)
            fprintf('  ??  Archivo vacío: %s\n', nombre_archivo);
            continue;
        end
        
        %% Submuestrear la señal
        % Crear vector de tiempo original (2 segundos)
        tiempo_original = (0:length(datos)-1) / frecuencia_original;
        
        % Submuestrear
        datos_submuestreados = datos(1:factor_submuestreo:end);
        tiempo_submuestreado = tiempo_original(1:factor_submuestreo:end);
        
        %% Guardar señal submuestreada en el directorio específico
        [~, nombre_base, ~] = fileparts(nombre_archivo);
        nombre_salida_txt = fullfile(ruta_submuestreadas, [nombre_base '_submuestreado_200Hz.txt']);
        
        % Guardar datos submuestreados en formato decimal (0.6432)
        fid = fopen(nombre_salida_txt, 'w');
        for j = 1:length(datos_submuestreados)
            fprintf(fid, '%.6f\n', datos_submuestreados(j)); % 6 decimales
        end
        fclose(fid);
        fprintf('  ? Señal submuestreada guardada en: %s\n', nombre_salida_txt);
        
        %% Crear y guardar gráfica de la señal
        figure('Position', [100, 100, 1200, 800]);
        
        % Título general (compatible con todas las versiones de MATLAB)
        ha = axes('Position',[0 0 1 1],'Xlim',[0 1],'Ylim',[0 1],'Box','off','Visible','off','Units','normalized', 'clipping' , 'off');
        text(0.5, 0.98, ['Procesamiento: ' nombre_base], 'HorizontalAlignment', 'center', 'FontSize', 14, 'FontWeight', 'bold');
        
        % Subplot 1: Señal original
        subplot(2,1,1);
        plot(tiempo_original, datos, 'b-', 'LineWidth', 1);
        title(['Señal Original - ' nombre_base], 'FontSize', 12);
        xlabel('Tiempo (s)');
        ylabel('Amplitud');
        grid on;
        xlim([0 2]);
        
        % Subplot 2: Señal submuestreada
        subplot(2,1,2);
        plot(tiempo_submuestreado, datos_submuestreados, 'r-o', 'LineWidth', 1.5, ...
             'MarkerSize', 3, 'MarkerFaceColor', 'red');
        title(['Señal Submuestreada (' num2str(frecuencia_submuestreo) ' Hz)'], 'FontSize', 12);
        xlabel('Tiempo (s)');
        ylabel('Amplitud');
        grid on;
        xlim([0 2]);
        
        % Guardar imagen en el directorio de submuestreadas
        nombre_salida_img = fullfile(ruta_submuestreadas, [nombre_base '_grafica_200Hz.png']);
        saveas(gcf, nombre_salida_img, 'png');
        fprintf('  ? Gráfica guardada en: %s\n', nombre_salida_img);
        
        close(gcf);
        
        %% Mostrar información de resumen
        fprintf('  ? Resumen:\n');
        fprintf('    - Muestras originales: %d\n', length(datos));
        fprintf('    - Muestras submuestreadas: %d\n', length(datos_submuestreados));
        fprintf('    - Frecuencia submuestreo: %d Hz\n', frecuencia_submuestreo);
        fprintf('    - Factor de submuestreo: %d:1\n\n', factor_submuestreo);
        
    catch ME
        fprintf('  ? Error procesando archivo: %s\n', nombre_archivo);
        fprintf('     Mensaje de error: %s\n\n', ME.message);
    end
end

fprintf('? Procesamiento completado!\n');
fprintf('? Todos los archivos guardados en: %s\n', ruta_submuestreadas);

% Mostrar contenido de la carpeta generada
fprintf('\n? Contenido del directorio creado:\n');
dir_content = dir(ruta_submuestreadas);
for j = 1:length(dir_content)
    if ~dir_content(j).isdir
        fprintf('   - %s\n', dir_content(j).name);
    end
end