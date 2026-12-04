extends RefCounted
class_name ConstLevelData

#region 游戏背景
## 游戏场景
enum GameBg {
	FrontDay,
	FrontNight,
	Pool,
	Fog,
	Roof,
	RoofNight
}

## 背景图
const GameBgTextureMap: Dictionary = {
	GameBg.FrontDay: preload("res://assets/image/background/background1.jpg"),
	GameBg.FrontNight: preload("res://assets/image/background/background2.jpg"),
	GameBg.Pool: preload("res://assets/image/background/background3.jpg"),
	GameBg.Fog: preload("res://assets/image/background/background4.jpg"),
	GameBg.Roof: preload("res://assets/image/background/background5.jpg"),
	GameBg.RoofNight: preload("res://assets/image/background/background6boss.jpg"),

}
#endregion

#region 音乐
enum GameBGM {
	FrontDay,
	FrontNight,
	Pool,
	Fog,
	Roof,
	MiniGame,
	Boss,
	Puzzle,
}

## BGM 资源路径
const GameBGMMap: Dictionary[GameBGM, String] = {
	GameBGM.FrontDay: "res://assets/audio/BGM/front_day.wav",
	GameBGM.FrontNight: "res://assets/audio/BGM/front_night.wav",
	GameBGM.Pool: "res://assets/audio/BGM/pool.wav",
	GameBGM.Fog: "res://assets/audio/BGM/fog.wav",
	GameBGM.Roof: "res://assets/audio/BGM/roof.wav",
	GameBGM.MiniGame: "res://assets/audio/BGM/mini_game.wav",
	GameBGM.Boss: "res://assets/audio/BGM/boss.wav",
	GameBGM.Puzzle: "res://assets/audio/BGM/puzzle.wav",
}
#endregion

#region 出怪
## 出怪模式。新增模式追加在末尾，保留关卡资源中已保存的枚举编号。
enum E_MonsterMode {
	Null = 0, ## 不启动自然波次，仍可配置开战时生成的僵王
	Norm = 1, ## 正常出怪模式
	HammerZombie = 2, ## 锤僵尸出怪模式
}
#endregion

#region 卡槽
## 卡槽模式
enum E_CardMode {
	Null,
	Norm,
	ConveyorBelt,
	Coin, ## 金币卡槽(雪人du狗小游戏)
}
#endregion

#region 罐子
## 罐子的生成模式
enum E_PotMode {
	Null, ## 无
	Weight, ## 根据权重随机生成罐子
	Fixd, ## 固定生成，随机位置
}
#endregion
