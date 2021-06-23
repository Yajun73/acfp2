<?php
	require_once("../php_python.php"); 
	$str = "Test, php invoke python ok!";
	// $arrayName = array('aaa' => 'vaaa', 'bbb' => 'vbbb', 'ccc' => 'vccc' );
	// echo json_encode($arrayName);
	$opt = $_GET['opt'];
	#$ret = ppython("hello::echo", $str);
	// $ret = ppython("gpio::get_gpio_main");
	// echo $ret;

	switch ($opt)
	{
		case "get_gpio_main":
			$ret = ppython("gpio::get_gpio_main");
			echo json_encode($ret);
		  	break;
		case "set_gpio_main":
			$idx 	= $_POST['idx'];
			$val 	= $_POST['val'];
			$ret = ppython("gpio::set_gpio_main", $idx, $val);
			echo $ret;
		  	break;
		case "get_gpio_abc":
			$ret = ppython("gpio::get_gpio_abc");
			echo json_encode($ret);
			break;
		case "set_gpio_abc":
			$idx 	= $_POST['idx'];
			$val 	= $_POST['val'];
			$ret = ppython("gpio::set_gpio_abc", $idx, $val);
			echo $ret;
		  	break;
		case "get_gpio_ioexpander":
			$ret = ppython("gpio::get_gpio_ioexpander");
			echo json_encode($ret);
			  break;	  	
		case "set_gpio_ioexpander":
			$idx 	= $_POST['idx'];
			$val 	= $_POST['val'];
			$ret = ppython("gpio::set_gpio_ioexpander", $idx, $val);
			echo $ret;
		  	break;
		default:
			echo "null";
	}

	//echo "100110";
?>