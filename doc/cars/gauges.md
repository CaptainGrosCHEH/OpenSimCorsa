## Animated gauges

There are two animated gauges supported in Speed Dreams currently:  
  
- Speedometer  
- Tachometer  

### Example  
```  
<section name="Graphic Objects">
	...
	<section name="Tachometer Needle">
		<attstr name="model" val="tachometer.acc"/>
		<attnum name="xpos" val="0.625"/>
		<attnum name="ypos" val="-0.137"/>
		<attnum name="zpos" val="0.579"/>
		<attnum name="angle" val="5.5"/>
		<attnum name="min angle" val="210.0"/>
		<attnum name="max angle" val="-30.0"/>
	</section>
	<section name="Speedometer Needle">
		<attstr name="model" val="speedometer.acc"/>
		<attnum name="xpos" val="0.625"/>
		<attnum name="ypos" val="-0.289"/>
		<attnum name="zpos" val="0.5755"/>
		<attnum name="angle" val="5.5"/>
		<attnum name="min angle" val="210.0"/>
		<attnum name="max angle" val="-30.0"/>
	</section>
</section>
```  


### Properties

#### model

Model used for animated gauge needle. Can be either `*.ac` or `*.acc` model. It is possible to use the same model for both gauges.

#### xpos, ypos, zpos

Positioning of the needle's rotating center related to the 0 point of the car in meters.

#### angle

Angle between needle rotation axis and car's X axis in degrees.

#### min angle, max angle

Identical to values described in Angles section of [indicators.md](indicators.md).