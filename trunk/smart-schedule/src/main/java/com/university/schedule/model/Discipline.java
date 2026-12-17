package com.university.schedule.model;

public class Discipline {
    private String id;
    private String name;
    private String shortName;
    private String defaultRoomCategory = "Любая";

    public Discipline() {}

    public Discipline(String id, String name, String shortName, String defaultRoomCategory) {
        this.id = id;
        this.name = name;
        this.shortName = shortName;
        this.defaultRoomCategory = (defaultRoomCategory != null && !defaultRoomCategory.isBlank())
                ? defaultRoomCategory : "Любая";
    }

    public String getId() { return id; }
    public void setId(String id) { this.id = id; }

    public String getName() { return name; }
    public void setName(String name) { this.name = name; }

    public String getShortName() { return shortName; }
    public void setShortName(String shortName) { this.shortName = shortName; }

    public String getDefaultRoomCategory() { return defaultRoomCategory; }
    public void setDefaultRoomCategory(String defaultRoomCategory) { this.defaultRoomCategory = defaultRoomCategory; }

    @Override
    public String toString() {
        return name;
    }
}
