package com.university.schedule.storage;

import com.fasterxml.jackson.databind.ObjectMapper;
import com.fasterxml.jackson.databind.SerializationFeature;
import com.university.schedule.model.GlobalSettings;
import com.university.schedule.model.ScheduleContext;
import java.io.File;
import java.io.IOException;

public class JsonStorageService {
    private final ObjectMapper mapper; //конвертер 

    public JsonStorageService() { 
        this.mapper = new ObjectMapper();
        this.mapper.enable(SerializationFeature.INDENT_OUTPUT); //красивый перенос
    }

    public void saveGlobalSettings(GlobalSettings settings, File file) throws IOException { //работа с диском может вызвать ошибку ввода-вывода (например, нет прав на запись или диск переполнен)
        if (file.getParentFile() != null) {
            file.getParentFile().mkdirs();
        }
        mapper.writeValue(file, settings); //записываем все объекты в джсун файл, сериализация 
    }

    public GlobalSettings loadGlobalSettings(File file) throws IOException {
        if (!file.exists()) { //проверка на открытие программы
            return new GlobalSettings();
        }
        return mapper.readValue(file, GlobalSettings.class); //десериализация
    }

    //слдеующее - сохранение всего расписания, логика работы та же

    public void saveScheduleContext(ScheduleContext context, File file) throws IOException {
        if (file.getParentFile() != null) {
            file.getParentFile().mkdirs();
        }
        mapper.writeValue(file, context);
    }

    public ScheduleContext loadScheduleContext(File file) throws IOException {
        if (!file.exists()) {
            return new ScheduleContext();
        }
        return mapper.readValue(file, ScheduleContext.class);
    }
}