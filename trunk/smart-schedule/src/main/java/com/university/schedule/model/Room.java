package com.university.schedule.model;

import java.util.ArrayList;
import java.util.List;

public class Room {
    private static final String DEFAULT_CATEGORY = "Стандартная";

    private String id;
    private String number;
    private String category = DEFAULT_CATEGORY;
    private int capacity;
    private List<LessonType> allowedTypes = new ArrayList<>();

    public Room() {
        // Пустой конструктор необходим для десериализации Jackson JSON
    }

    public Room(String id, String number, int capacity, List<LessonType> allowedTypes) {
        this(id, number, DEFAULT_CATEGORY, capacity, allowedTypes);
    }

    public Room(String id, String number, String category, int capacity, List<LessonType> allowedTypes) {
        this.id = id;
        this.number = number;
        this.category = (category != null && !category.isBlank()) ? category : DEFAULT_CATEGORY;
        this.capacity = capacity;
        if (allowedTypes != null) this.allowedTypes = allowedTypes;
    }

    public String getId() { return id; }
    public void setId(String id) { this.id = id; }
    public String getNumber() { return number; }
    public void setNumber(String number) { this.number = number; }
    public String getCategory() { return category; }
    public void setCategory(String category) { this.category = category; }
    public int getCapacity() { return capacity; }
    public void setCapacity(int capacity) { this.capacity = capacity; }
    public List<LessonType> getAllowedTypes() { return allowedTypes; }
    public void setAllowedTypes(List<LessonType> allowedTypes) { this.allowedTypes = allowedTypes; }
}
