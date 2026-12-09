package com.university.schedule.model;

import java.time.LocalDateTime;
import java.time.ZoneId;
import java.time.format.DateTimeFormatter;

public class AuditLogEntry {
    private String timestamp;
    private String category;
    private String action;

    public AuditLogEntry() {
        // Пустой конструктор необходим для десериализации Jackson JSON
    }

    public AuditLogEntry(String category, String action) {
        this.timestamp = LocalDateTime.now(ZoneId.systemDefault())
                .format(DateTimeFormatter.ofPattern("dd.MM.yyyy HH:mm:ss"));
        this.category = category;
        this.action = action;
    }

    public String getTimestamp() { return timestamp; }
    public void setTimestamp(String timestamp) { this.timestamp = timestamp; }

    public String getCategory() { return category; }
    public void setCategory(String category) { this.category = category; }

    public String getAction() { return action; }
    public void setAction(String action) { this.action = action; }
}
