package com.university.schedule.model;

public class Subject {
    private static final String ANY_CATEGORY = "Любая";

    private String id;
    private String disciplineId;
    private String name;
    private LessonType type;
    private String requiredRoomCategory = ANY_CATEGORY;
    private WeekType preferredWeekType = WeekType.BOTH;
    private int totalLessons;
    private int startWeek;
    private int endWeek;
    private String teacherId;
    private String groupId;
    private String subgroupId;
    private String streamId;

    public Subject() {
        // Пустой конструктор необходим для десериализации Jackson JSON
    }

    // Конструктор на 9 параметров (для совместимости с ScheduleValidatorTest)
    public Subject(String id, String name, LessonType type, int totalLessons, int startWeek, int endWeek,
                   String teacherId, String groupId, String subgroupId) {
        this(id, null, name, type, ANY_CATEGORY, WeekType.BOTH, totalLessons, startWeek, endWeek, teacherId, groupId, subgroupId, null);
    }

    // Конструктор на 10 параметров (с категорией аудитории)
    public Subject(String id, String name, LessonType type, String requiredRoomCategory,
                   int totalLessons, int startWeek, int endWeek,
                   String teacherId, String groupId, String subgroupId) {
        this(id, null, name, type, requiredRoomCategory, WeekType.BOTH, totalLessons, startWeek, endWeek, teacherId, groupId, subgroupId, null);
    }

    // Конструктор на 11 параметров (с категорией аудитории и типом недели)
    public Subject(String id, String name, LessonType type, String requiredRoomCategory,
                   WeekType preferredWeekType, int totalLessons, int startWeek, int endWeek,
                   String teacherId, String groupId, String subgroupId) {
        this(id, null, name, type, requiredRoomCategory, preferredWeekType, totalLessons, startWeek, endWeek, teacherId, groupId, subgroupId, null);
    }

    // Полный конструктор на 13 параметров (с привязкой к справочнику дисциплин и потоку)
    public Subject(String id, String disciplineId, String name, LessonType type, String requiredRoomCategory,
                   WeekType preferredWeekType, int totalLessons, int startWeek, int endWeek,
                   String teacherId, String groupId, String subgroupId, String streamId) {
        this.id = id;
        this.disciplineId = disciplineId;
        this.name = name;
        this.type = type;
        this.requiredRoomCategory = (requiredRoomCategory != null && !requiredRoomCategory.isBlank()) ? requiredRoomCategory : ANY_CATEGORY;
        this.preferredWeekType = preferredWeekType != null ? preferredWeekType : WeekType.BOTH;
        this.totalLessons = totalLessons;
        this.startWeek = startWeek;
        this.endWeek = endWeek;
        this.teacherId = teacherId;
        this.groupId = groupId;
        this.subgroupId = subgroupId;
        this.streamId = (streamId != null && !streamId.isBlank()) ? streamId.trim() : null;
    }

    public String getId() { return id; }
    public void setId(String id) { this.id = id; }

    public String getDisciplineId() { return disciplineId; }
    public void setDisciplineId(String disciplineId) { this.disciplineId = disciplineId; }

    public String getName() { return name; }
    public void setName(String name) { this.name = name; }

    public LessonType getType() { return type; }
    public void setType(LessonType type) { this.type = type; }

    public String getRequiredRoomCategory() { return requiredRoomCategory; }
    public void setRequiredRoomCategory(String requiredRoomCategory) { this.requiredRoomCategory = requiredRoomCategory; }

    public WeekType getPreferredWeekType() { return preferredWeekType; }
    public void setPreferredWeekType(WeekType preferredWeekType) { this.preferredWeekType = preferredWeekType; }

    public int getTotalLessons() { return totalLessons; }
    public void setTotalLessons(int totalLessons) { this.totalLessons = totalLessons; }

    public int getStartWeek() { return startWeek; }
    public void setStartWeek(int startWeek) { this.startWeek = startWeek; }

    public int getEndWeek() { return endWeek; }
    public void setEndWeek(int endWeek) { this.endWeek = endWeek; }

    public String getTeacherId() { return teacherId; }
    public void setTeacherId(String teacherId) { this.teacherId = teacherId; }

    public String getGroupId() { return groupId; }
    public void setGroupId(String groupId) { this.groupId = groupId; }

    public String getSubgroupId() { return subgroupId; }
    public void setSubgroupId(String subgroupId) { this.subgroupId = subgroupId; }

    public String getStreamId() { return streamId; }
    public void setStreamId(String streamId) { this.streamId = (streamId != null && !streamId.isBlank()) ? streamId.trim() : null; }
}
