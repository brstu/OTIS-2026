package com.university.schedule.model;

public class Lesson {
    private String id;
    private String subjectId;
    private String roomId;
    private int dayOfWeek;
    private int lessonNumber;
    private WeekType weekType;
    private boolean pinned; // true = пара жёстко закреплена, автосоставление её не двигает и не удаляет

    public Lesson() {}

    public Lesson(String id, String subjectId, String roomId, int dayOfWeek, int lessonNumber, WeekType weekType) {
        this(id, subjectId, roomId, dayOfWeek, lessonNumber, weekType, false);
    }

    public Lesson(String id, String subjectId, String roomId, int dayOfWeek, int lessonNumber, WeekType weekType, boolean pinned) {
        this.id = id;
        this.subjectId = subjectId;
        this.roomId = roomId;
        this.dayOfWeek = dayOfWeek;
        this.lessonNumber = lessonNumber;
        this.weekType = weekType;
        this.pinned = pinned;
    }

    public String getId() { return id; }
    public void setId(String id) { this.id = id; }

    public String getSubjectId() { return subjectId; }
    public void setSubjectId(String subjectId) { this.subjectId = subjectId; }

    public String getRoomId() { return roomId; }
    public void setRoomId(String roomId) { this.roomId = roomId; }

    public int getDayOfWeek() { return dayOfWeek; }
    public void setDayOfWeek(int dayOfWeek) { this.dayOfWeek = dayOfWeek; }

    public int getLessonNumber() { return lessonNumber; }
    public void setLessonNumber(int lessonNumber) { this.lessonNumber = lessonNumber; }

    public WeekType getWeekType() { return weekType; }
    public void setWeekType(WeekType weekType) { this.weekType = weekType; }

    public boolean isPinned() { return pinned; }
    public void setPinned(boolean pinned) { this.pinned = pinned; }
}
